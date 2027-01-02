# Time to Kill jobs - First person

Job descriptions and work logs for D11, D12, D14, D35, D36, D47, D48 and D65.
Status and dependencies are on [the job board](../MODERNIZATION_JOBS.md); the
dated session log is in the `log-YYYY-MM.md` files beside this one. Moved
verbatim from the board on 2026-11-10 (D58), one section per job in ID order.

## Weapon-grip and medieval-wall follow-ups - 2026-10-26

Research and backlog creation authorized; implementation explicitly not started.
[Note 263](documentation/263-weapon-grips-and-medieval-wall-intake.md) records source
findings, video review, uncertainty, investigation routes and regression criteria.

## User-reported follow-ups queued 2026-10-25

All five entries are backlog only, not investigated or reproduced in this intake.
The user explicitly requested no job work yet and authorized documentation,
commit and push only. **D35J4 (bug 5) is first when work is later authorized.**
Other reports have no requested execution order. Modernized is the target;
Vanilla must remain unchanged in play. Slot numbers describe the user's current
saves and are not immutable fixtures; future tests must use private copies.

## Jobs

### D11 — First-person playable prototype

Build an optional eye-level camera using the verified movement and aiming foundation. Investigate head/body visibility, near-plane clipping and room/portal culling. Keep third-person available as a fallback for unsupported states.

**Acceptance:** a documented first-level route is playable with correct collision and shot direction, no obstructing head geometry and no missing rooms caused by the camera offset. Mark unsupported states explicitly; moving the camera alone does not complete the job.

**Done - user accepted 2026-09-29** after an extended play session; the user marked all of these jobs as accepted.
**P** toggles an eye-level view in Modernized
(independent camera); saved as profile schema 13 `view`, `--view first|third`.
The eye follows Duke's neck joint through the original camera solve, the head
joint is skipped only during Duke's draw, and the render gets a shorter
projection distance (about 64 degrees). An isolated first-level route (street,
club door fight, doorway threshold, entry hall, main room, jump, crouch, P
toggle) passed its 14 checks. Swimming and jetpack flight blend back to third
person. Known limit: steep-angle wall contact can drop wall polygons (D11B).
See [D11 first person](documentation/61-d11-first-person.md).

### D11A — Scroll-wheel zoom lock into first-person

**Canceled 2026-09-29 by the user:** the D11 `P` toggle works well enough for
entering first person, so a scroll-wheel lock is not wanted. Kept for reference.

**Todo from 2026-09-27 playtest.** Player wants Fallout/Skyrim-style entry: scroll
the existing third-person distance inward until the view locks into first-person,
then scroll out to return. Coordinate with D10 distance and D11 eye-level camera;
do not break Alt-wheel distance, weapon wheel, or Vanilla.

**Acceptance:** continuous distance scroll reaches a documented first-person lock
without FOV hacks alone; unlock returns to the preferred third-person distance;
unsupported states fall back cleanly; aiming/movement remain coherent.

### D11B - First-person near-wall polygon clipping

**Done (2026-09-29, user accepted).** Host near clipping for the two level mesh
renderers (`0x80011020` world, `0x80010000` object) while the eye view is live;
see [the engineering note](documentation/62-d11b-near-clip.md) and the work log.
Original report from D11: pressed against a wall and looking along it at
a steep angle, the first-person view loses or tears the wall polygons that
reach beside or behind the eye (club side wall, about 60 degrees off its
normal). The D11 attribution to `0x8002f1e0` was wrong; that routine draws a
horizontal grid surface. A shorter projection distance (192-256) and moving
the eye back 64-128 did not fix it.

**Acceptance:** the documented D11 wall-contact cases (head-on and 30-90 degree
oblique in the club and a first-map corridor) render without black or torn
wall polygons; third person, Vanilla and the frame budget are unchanged.

### D11C - Savestates can keep Duke's first-person head hidden (slot 12)

**Done - user accepted 2026-09-30:** the user confirmed Duke's head is back. A stale head-hide bit is reclaimed at Duke's
next draw in either view, so loading slot 12 (or any save taken in first
person) shows the head again. Verified that the original never sets bit 0 on
a joint record. The save file itself is not rewritten. See the work log.

**Found 2026-09-30 (user noticed it was specific to slot 12):** in the eye
view, `first_person_draw` (`recomp/src/ttk/first_person.inc`) sets bit 0 of the
flag byte on Duke's head-joint record (joint 9, `[player+0x40]+0x44+0x28*9`)
from Duke's draw entry to the next object-list step, and `head_restore`
clears it. The user's slot-12 savestate was captured inside that window: on a
private copy, the head record flag reads `01` right after loading (all other
joints `00`; slot 1 reads `00`). After a load the host `head_flag` is 0 and
`first_person_draw` deliberately refuses to take ownership of an already-set
bit, so nothing ever clears it and Duke is headless in every view.

**Acceptance:** a save taken in first person can never carry the hidden head.
Two options: clear the bit before a savestate is written, or safely reclaim a
stale bit after a load. First verify whether the original game ever sets bit 0
on Duke's joint 9 itself, so a real hide is never undone. Loading the existing
slot-12 copy shows Duke's head in third person, while first person still hides
it. Add a native test case. Vanilla is unchanged; slot 12 itself is repaired
only if the user asks.

### D11D - First-person eye height from Duke's real proportions (game-wide)

**Accepted - user confirmed 2026-10-05:** both jobs accepted as complete. Cause: the cowboy costume (levels 1, 2, 3
and 27, the Old West levels) orders Duke's 19 joints differently. The eye
followed joint 9, which is the neck in every other costume but a hip-height
part in the cowboy model, so the eye sat about 300 units low (waist height).
The eye, head hide, weapon torso reference and arm hiding now find their
joints through the model's own part table (`desc+0x24`, the same table the
game reads the right hand from). The neck is now 691-705 above the toes in
all 21 selectable levels. Shared with D12B; see the work log.

**User report, 2026-10-04 (D22A playtest).** UI slot 8: stand next to
the dancer in first person and Duke appears to be at about her waist height.
Press **P**: in third person Duke is about her height or slightly taller. The
first-person eye/camera height does not match Duke's actual size.

Reproduction saves are the player's own UI slots (savestate files 07/08 in
`recomp/saves/local-play/openbios`, written 2026-10-04 18:01/18:04): UI slot 8
= file 07 SHA-256 `7699132e7e6df9ac13e8925fe5240656a2002ac2c90aeece7b0c174b054dc119`,
UI slot 9 = file 08 SHA-256 `f88cd1a65e67ed0cd59f3c811fb54e52222db6e8dfd210dd30a80929340e5bb6`,
both in LEVEL01 (the Old West map the user calls Level 2). Test only on dated
private copies; verify these hashes first, since slot numbers get reused.

Investigate Duke's actual actor/model height, the first-person camera origin
and eye anchor (`first_person_anchor`, D11/D11C), our view offsets and
projection, stance/crouch state, and whether the result varies between levels,
costumes or player states. Derive a believable eye height from Duke's real
proportions.

**Game-wide:** fix the shared first-person system. Do not add a LEVEL01 or
per-level camera offset.

**Regression evidence, 2026-10-05 (user, D22B game-wide playtest):** Duke's
first-person height looks correct in the medieval levels and in the Roman /
HOG HEAVEN area, believable against the surrounding characters. The LEVEL01
report above is still open; any fix must keep those levels looking right.

**Acceptance:** in slot 8 the dancer and Duke read as similar heights in both
views; the first map's accepted first-person routes (apartment, club, subway,
crouch, ladders, swim) still look right; the user confirms.

### D11E - First person while swimming (game-wide)

**Done (user-accepted 2026-10-24).** User accepted first-person swimming and explicitly requested lock-in and closeout. Stable surface/underwater eye, animated weapon display, replay state and swim holster presentation are accepted. Mantles retain the established third-person traversal view. [Note 216](documentation/216-d11e-first-person-swimming.md) preserves implementation, test evidence and coverage limits; [note 215](documentation/215-d11e-first-person-swimming-research.md) records the research. Accepted executable: `6725addce03114878375d08d81331a4bd4032aa5169d21fff74a586602b73ea6`.

**Found by the D22B survey, 2026-10-04.** In BLOOD BATHS (and any deep
water) Duke swims in modes 4/5 (anims 122-128). The Modernized swim controls
and mouse camera own it (D08M/D08O), but `first_person.inc` deliberately treats
swim modes as unsupported, so a first-person player is shown the orbit view
until Duke leaves the water. Reach it with `level 12` and walk into the pool.

Give swimming a first-person eye view (head/eye anchor while the body pitches,
near-surface and waterline behavior, weapon/hands presentation, the D08O
mantle-only exit), or document why a state must stay in the orbit.

**Game-wide:** the shared swim/first-person system, not one level's pool.

**Acceptance:** first person stays active through entering, swimming, diving,
surfacing and leaving the water in at least two different levels; third person
and Vanilla unchanged; user confirms it reads well.

### D11F - First person while flying the jetpack (game-wide)

**Done (2026-10-24).** User accepted the final slot-12 correction and explicitly
requested closeout First person stays
active in Modern, Classic and EDuke32. Modern/EDuke32 keep the pack running at
floor/platform hover, descend below departed platforms and retain the chosen
height on release; reflected flames are visible. Native suites and private
flight/platform routes are recorded in
[note 220](documentation/220-d11f-first-person-jetpack.md), with coverage limits.
Implementation and documentation closeout authorized as MusicMonsterMod.

Original user request, 2026-10-06: a new job for a first-person jetpack view.

Give jetpack flight a first-person eye view for every jetpack scheme (Modern,
Classic, and the EDuke32 scheme from D08S once it exists): eye anchor through
take-off, hover bob, flight lean and landing; weapon/hands presentation and
the D08Q3 view aiming and crosshair in first person; ceilings and near-wall
clipping (D11B); clean hand-off at J on/off, fuel-out and death. Document any
state that must stay in the orbit.

**Game-wide:** the shared jetpack/first-person system, not one level.

**Acceptance:** first person stays active through take-off, flight, hover,
firing and landing in at least two levels with each jetpack scheme; third
person, ground first person and Vanilla unchanged; the user confirms it reads
well.

### D11G - New level can start in third person with first person selected

**Canceled 2026-10-21: cannot reproduce.** The user could not
reproduce it either and asked to close it as cannot reproduce. Reopen if it is seen again. The user later clarified
that the left click was simply how they restored the view, not the only way.

**Work log (2026-10-21, no repro; no code changed).** Private copy of the
player's UI slot 11 (file slot 10, SHA-256
`436ae18d35c2287783b9324ae363c3aa1b3939ed095311435237b668c1a466c0`, saved
on the LEVEL 0 statistics screen), private cards and port 9391, harness in
`recomp/analysis/d11g-fp-start/` (local only: `x1.py` real keys on private
Xvfb with the real capture logic, `g1.py` real GPU offscreen). Every route
started the next level (level 1) in first person with no input: debug load
then Enter on CONTINUE; pause menu LOAD GAME; title LOAD GAME after launch;
F3 load menu during play; statistics SAVE GAME then CONTINUE; the player's
own profile copy (120 fps, distance 1728, right shoulder, corrected
precision) in a window and on the real GPU at 120. In each, the mouse was
captured automatically when gameplay appeared (about 6.5 s after Enter
under Xvfb) and the eye view blended in within about 0.6 s. Code reading:
the gameplay input frame carries the first-person preference only while
the mouse is captured, so uncaptured play shows the original third-person
camera; recapture follows the automatic offer (needs `initial_capture`,
window focus, no Escape hold) or F10. Candidate causes if it returns: the
window losing focus during the level load, an F10 opt-out, or a level-start
state that keeps the camera lease inactive. A session log from the
occurrence would decide it.

Opened 2026-10-21 (user, when accepting D20D; not actioned): starting a new
level might load Duke in third person when first person was already selected,
for example loading the slot 11 save and starting the next level; a left
mouse click returned the view to first person.

Reproduction to confirm: player UI slot 11, finish the level and CONTINUE
from the statistics screen (or `endlevel`), with first person selected.
Expected: the next level starts in first person, as in D22A / D22B. Left
click (fire) bringing first person back suggests the view is restored by a
later event rather than kept across the level start. Fix it game-wide, not
for one level, and check other level starts (new game, level select,
CONTINUE after a death) and the D11C head-visibility state.

**Acceptance:** with first person selected, every level start reached by
finishing a level (and the other starts above) begins in first person with no
input needed; third person is kept when it is selected; Vanilla unchanged;
the user confirms from slot 11.

### D11E1 - First person drops while swimming underwater (level 6 moat)

**Status:** Done (user-accepted 2026-11-19). **Dependencies:** D11E.

**Report (2026-11-19 closeout, field laptop playtest):** first person dropped
to the third-person camera a few times while Duke swam underwater in the
level 6 moat with Double Duke (logged as seen, not changed). Selected by the
user, with testing allowed on the field laptop, the TV PC and the desktop,
using the screen.

**Scope:** game-wide swim presentation (the shared lease and eye), not the
moat. **Acceptance:** first person stays in the eye view through underwater
and surface swimming where the player saw drops; third person, the water
exit, the other D11E transitions and Vanilla unchanged; the user confirms in
play.

**Work log (2026-11-19, implemented; [note 514](../documentation/514-d11e1-swim-water-plane-lapse.md)).**
The laptop's session log has ten `unsupported-camera` refusals in about 5 s,
all native underwater swim (5/5, 127/128) with Duke owning the camera. The
water plane `+0x834` is a per-room query (`0x8005b85c` from the room byte
`+0x2e`) that can return no water while the native swim continues;
`state()` admitted swim poses only through `in_water_early()`, so the
presentation lease refused. A natural lapse did not reproduce in about 25
minutes of private moat swimming; a dry room written into `+0x2e` gave the
player's exact line, and the developer test word `nowater` (held, in
`DNTTK_TEST_INPUT`) gives a deterministic lapse. Change: the presentation
lease and the first-person swim eye follow the native swim states (mode 4/5,
122-133) through a lapse; the surface eye uses the body offset without a
plane; movement leases unchanged. Diagnostics: a `[TTK swim] water plane
lapsed` line per episode, `fp.swim_plane_lapses`, and the `[TTK lease]
inactive` line now names word 0, back-pointer, room, plane, y and mask.
A/B with held `nowater`: base build first person in 3 of 224 lapse samples
(4 refusals), fix 226 of 226 (0 refusals); third person refusals 5 to 1 (the
one left is a pre-existing jetpack landing on land). No-lapse free swim and a
first-person water exit identical on both builds. Field laptop real screen (fix built there): first person 213/213 lapse samples, no refusal; free swim clean. Local unit tests 266 OK,
`ttk-input-test` passes. Remaining: the natural trigger in the moat is not
found (the next one names its room and position in the log); the swim
movement lease still needs a plane; the user's playtest decides acceptance.

**Playtest (2026-11-19, field laptop, `play-20261119-150713.log`): accepted.**
Three natural lapses, each "view kept": room 20 (the south-east moat room),
anim 128 at 5/5, root y 11932-12694 (3700-4500 below the 8192 surface,
deeper than any lab run reached), water mask 0: the native query finds no
water near the bottom of that room. One unrelated refusal: anim 191 at 8/0
(a pole or chain step-off clip from ground mode) in dry room 42.

### D12 — First-person weapons and state polish

**Done - user accepted 2026-09-30.**
after six framing passes. Duke's own right hand and the
original weapon meshes are drawn in front of the eye in first person, held in
each weapon's own firing pose, drawn over walls, with the original muzzle flash
and a short kick, each weapon framed per the user's playtests (Devastator-style
twin cannons, HUD on top). No new assets. See
[D12 first-person weapons](documentation/63-d12-first-person-weapons.md) and
the work log. Known limits: instant holster/draw, no left hand, reload motions
not shown, projectile origin still at the real hand. The kick leaving first
person is D12A (quick kick, Done).

Resolve held-weapon presentation, body visibility, eye height, recoil, traversal, death and scripted sequences. Decide whether existing geometry is sufficient before proposing new assets.

**Acceptance:** tested weapon/state combinations are usable without clipping or misleading muzzle placement; camera transitions remain coherent; third-person and Vanilla still pass their routes. Document any optional new assets and their provenance.

### D12A - First-person kick without leaving the eye view

**Done - user accepted 2026-09-30.** Queued by the user on 2026-09-29: in first
person, kicking (Q, the original Boot melee) dropped out of the eye view to
the original third-person camera. On 2026-09-30 the user asked for no spinning
martial-arts kick in first person, but a Duke Nukem 3D style kick with Duke's leg,
more accurate to aim. Delivered: in the eye view Q is a short quick kick with
any weapon, moving or standing, drawn with Duke's own right-leg meshes posed
from the original front kick (animation 115), hitting along the crosshair with
the original kick's damage sphere, radius and damage formula. Boot-selected
original kick requests (Q, E, held attack) are converted to it. See
[D12A first-person kick](documentation/65-d12a-first-person-kick.md).

**Acceptance (revised with the user's direction):** in first person a
standing and a moving kick, holstered and armed, stay in first person with the
view aim intact and no full-body spin; the leg reads as a kick; the kick hits
what the crosshair is on through the original damage path; third person and
Vanilla keep the original kick. The user accepted no knockback and the lower
damage per kick after the first playtest; the kick must hit low props under
the crosshair without crouching, kick on a held left-click with the Boot while
moving, and show a tuned thigh (second pass, Needs playtest).

### D12B - Costume-aware first-person kick leg (game-wide)

**Accepted - user confirmed 2026-10-05** (with D11D). Rule: the kick draws Duke's right-leg
*parts* 5-8 (hip, knee, ankle, toe) from whichever model he currently wears,
found through the model's part table. Medieval and Roman were right because
their models share the first map's joint order (leg joints 14-17); the
cowboy model has the leg at joints 5-8, where joints 14-17 hold other parts.
Later levels inherit the rule. Shared cause with D11D; see the work log.

**User report, 2026-10-04 (D22A playtest).** UI slot 8 or 9: Duke wears
a different costume in LEVEL01, but the first-person quick kick (D12A) still
shows the first map's leg appearance.

Reproduction saves are the player's own UI slots (savestate files 07/08 in
`recomp/saves/local-play/openbios`, written 2026-10-04 18:01/18:04): UI slot 8
= file 07 SHA-256 `7699132e7e6df9ac13e8925fe5240656a2002ac2c90aeece7b0c174b054dc119`,
UI slot 9 = file 08 SHA-256 `f88cd1a65e67ed0cd59f3c811fb54e52222db6e8dfd210dd30a80929340e5bb6`,
both in LEVEL01 (the Old West map the user calls Level 2). Test only on dated
private copies; verify these hashes first, since slot numbers get reused.

Find how the original game represents Duke's per-level costume/appearance
(model, texture page/CLUT, part tables) and make the first-person kick leg
follow Duke's current visual state rather than a fixed leg. Do not hard-code
"level 2 uses leg B" if the game has a meaningful current-costume concept to
derive from.

**Acceptance:** the kick leg matches Duke's third-person costume in the first
map and in LEVEL01, by the same rule; the user confirms. Record the rule so
later levels inherit it.

**Regression evidence, 2026-10-05 (user, D22B game-wide playtest):** the
first-person kick already shows Duke's medieval costume
and his Roman / HOG HEAVEN costume correctly. Find out why those eras
are right and LEVEL01 is not before changing anything, and keep them right.

### D12C - Kick impact sound on a real hit only

**Done - user accepted 2026-10-08.** Implemented 2026-10-08. A kick that connects plays the
game's own wall-bump thud `0x2007` (bank 2 entry 7, SPU sample `0x1BAA0`, the
bump call `0x8006b270(0x2007, Duke+4, 0x800)` at `0x800538bc`, no vocal in
it), played one octave up at three times its table volume (user tuning), once,
at the first contact (a still-playing `0x2007` from the wall bump is stopped
first); empty air, missed and out-of-range kicks stay
silent. Contact is the damage sphere's own hit result (it stores the attacker
in its frame only on a hit); walls are the original segment query's world hit
where the boot reaches. First-person quick kick and the third-person original
kick (new entry hook `0x800A979C`, ra `0x80049098` only; the host makes the
same sphere call and the original call is left touching nothing), Modernized
only. See [note 131](documentation/131-d12c-kick-impact.md).

User request, 2026-10-08. Small audio/game-feel job.

**Problem.** When Duke's kick connects (a wall, a breakable crate, an enemy or
another object that takes melee damage) there is little or no physical impact
sound, so the hit feels weightless. It is most noticeable with crates that need
several kicks: the individual kicks are nearly silent.

**Rule.** The sound comes from the authoritative kick hit result, never from the
button press or an animation frame:

- kick -> no collision -> silent;
- kick -> wall -> impact sound;
- kick -> crate/object -> impact sound;
- kick -> actor/enemy -> impact sound.

Do not build a second, audio-only approximation of the kick collision if the
existing melee/kick logic already says whether the attack connected.

**Candidate sound (research clue, verify).** When Duke runs or jumps into a
wall, two sounds can play: Duke's grunt/vocal, and a generic physical
impact/thud under it. The user wants that **non-vocal thud**, never the grunt.
It may be a Duke 3D-inherited sound; treat that only as a clue. It already
exists in TTK's resources (the game plays it on wall collision): find the sound
the game is already playing; do not add a new Duke 3D asset. Useful tools from
D08A10/D27A: the `0x8006b73c` entry log (`controls.steroid_beat.log`), SPU
KEYON capture (`spu_events`) to tell which sample is which, the debug
`sfx <id>` console command, and the note that non-positional sounds use
`0x8006bbd8` instead ([note 129](documentation/129-d08a10-steroids-heartbeat.md),
[note 130](documentation/130-d27a-silent-shift.md)). D12A has the first-person
quick kick's hit sphere and sound notes.

**Avoid duplicates.** Some targets may already play their own impact/damage
sound. Trace the kick/damage/collision paths and place the sound at the most
appropriate common point, so one kick never plays the same sample two or three
times through different paths. Where a target already gives fitting impact
feedback, keep it rather than layering an identical sound on top. Enemy pain
sounds, vocals and damage sounds stay as they are; the new impact complements
them.

**Scope.** Audio only. Do not change kick damage, range, timing, animation,
quick-kick controls, object health, enemy damage reactions or collision
geometry. Vanilla stays original; Modernized-only unless the user decides
otherwise when selecting it.

**Acceptance.**
1. The existing wall-collision impact sound is located.
2. It is separated from Duke's accompanying grunt/vocal.
3. Its sound resource/ID (bank, index, SPU sample) is recorded.
4. The authoritative successful-hit point in the kick logic is identified.
5. The cleanest trigger point is chosen and documented.
6. Empty-air kicks stay silent.
7. A wall kick plays the sound once, at contact.
8. Each successful kick on a breakable object (e.g. a multi-kick crate) plays
   the sound; damage and destruction unchanged.
9. A successful kick on an enemy/actor gives fitting impact feedback.
10. Failed/out-of-range kicks stay silent (seeing a target in front of Duke is
    not enough; the boot must connect).
11. No duplicate playback where the target already has related impact/damage
    audio.
12. All existing kick damage and gameplay behavior is preserved.

Goal (user): if Duke's boot actually hits something, the impact is heard; if
it hits nothing, nothing is heard.

### D12D - First-person rocket launcher blocks the view in Challenge Stage 4

**Done (user-accepted 2026-10-22).** Separate upgrade records 27/28/29 now share
the complete base first-person framing, including firing seeds. Challenge
stages 23/24/25 and all six campaign upgrades checked; native suites pass.
User fully accepted and authorized closeout. [Note 199](documentation/199-d12d-upgraded-viewmodels.md).

**Original user report, 2026-10-08:** in challenges, level 24, Duke spawns with
the rocket launcher, and in first person it obscures the view; a similar bug
appeared early on when first person was first created. Evidence: `research/rocket-launcher-challenge.png`
(the launcher fills the middle of the screen in first person).

Historical lead (resolved in note 199): challenge stages 21-26 set upgrade bit (level - 21)
in `player+0x85f` (`0x800950cc`), so stage 4 (level 24) upgrades weapon 8,
the RPG, which `0x8003df40` resolves to record 29 (Incendiary RPG). The D12
first-person tables in `recomp/src/ttk/first_person.inc` (`weapon_slot_offset`,
`weapon_slot_tilt`, `fire_poses`) only cover slots 0-11, so 27 (HiTemp), 28
(Laser Gatling) and 29 (Incendiary RPG) may get no framing at all. If so, the
same view would appear after `dnupgrade` in any level. Check every upgraded
form, not just the RPG.

**Game-wide:** upgraded weapons in first person anywhere (challenge stages,
`dnupgrade`), not only level 24.

**Acceptance:** in first person the upgraded weapons (27, 28, 29 and the
in-place upgrades 4, 5, 10) are framed like their base weapons and never block
the view, at rest and firing, in Challenge Stage 4 and after `dnupgrade` in a
campaign level; base weapons, third person and Vanilla unchanged; the user
confirms.

### D12E - Third-person quick kick (research report first)

**Status: Done (research closed by the user 2026-11-04; [note 381](documentation/381-d12e-third-person-kick-research.md); implementation D12E1, D12E2). Dependencies: D12A, D12C, D10F1.** User (2026-11-04, playing
in third person after D10F1): the original third-person kicks are so slow that
Duke gets hurt when using them seriously, which makes third-person play hard;
the quick kick should be as quick and spammable as in first person, giving more
offense. The user also stressed third person as the game's original identity,
to be made to look, feel and play right.

Scope: a Modernized option (toggle) between the original kick and a quick
kick in third person, with the D12A cadence, reach, damage path and D12C
impact sound; Vanilla, first person and the original-kick setting unchanged.
It must look professional, not a sped-up spin.

Report first (deep research): how third-person action games present a fast
melee kick or boot (duration, wind-up/recovery, upper-body layering so the
weapon and aim stay up, root motion, hit-stop, camera response); what the
original animation set offers (animation 115 front kick used by D12A, the
existing kick clips and their timing); options from retiming or cutting an
original clip, a partial-body leg layer over the current pose, to a new
authored clip (Blender allowed, following the D08A28 style guide and the
D36 first-person presentation audit for ownership). Measure the current
third-person kick timings in game, propose one approach with its timing
budget, and the toggle's menu home. No implementation until the user
selects it.

### D12E1 - Spectacular third-person quick kick (legs layer)

**Status: Done (accepted by the user 2026-11-04, revision 3; [note 382](documentation/382-d12e1-third-person-quick-kick.md)). Dependencies: D12E, D08K4.** Implement the locked design in
[note 381](documentation/381-d12e-third-person-kick-research.md) section 6
(the user asked for a spectacular custom kick built to the recommendation;
inspiration ARPGs and character action, twitchy third-person visuals).

- Authored legs-and-pelvis clips on channel 0 (the D08K4 crouch-walk path,
  `ttk-anim.pack`, new `ttk_quick_kick.py`), keyed from 115, foot IK on the
  support leg, plus the mirror for the other leg; arms, chest, head and
  weapon stay on the original aim. Any weapon or holstered; standing, walking,
  running on the ground.
- Budget: coil 0-67 ms, chamber 67-117, snap in about 2 frames, strike held
  to about 283, settle with overshoot, chain point 350, done 450 ms; hits
  133-333 ms through the D12A sphere aimed from Duke's hip; fire available.
- Alternating legs when chained; Duke-only hit-pause (about 50 ms, taken from
  the recovery) and a camera punch only on a real hit; the original spark
  burst `0x8006d594(6, ...)` at the contact; whoosh at the snap (verify
  `0x1000` is not a vocal), D12C impact with about +/-5% pitch variation;
  whiffs whoosh only.
- Pace capped at walking during 0-350 ms; 30-40 unit step on the snap through
  Duke's collision; no magnetism.
- ADVANCED > COMBAT > KICK: QUICK / ORIGINAL (`controls.third_person_kick`,
  `DNTTK_TP_KICK`), QUICK default; ORIGINAL and Vanilla keep 112-115
  exactly; first person unchanged. GAME_MANUAL.md.

**Acceptance:** in third person Q kicks with any weapon while standing,
walking and running; first contact within about 150 ms of the press and
about 0.45 s per kick, chaining and a held Q repeating; the aim and weapon
stay up and firing works during the kick; legs alternate; the clip reads as
an authored snap kick at 60, 120 and 180 Hz (contact sheets plus the user's
judgment); hit-pause, camera punch and spark only on real
hits; damage per kick as in first person; ORIGINAL, first person and Vanilla
unchanged (native suites, Vanilla route); frame budget unchanged.

### D12E2 - Third-person kick finisher and enemy payoff

**Status: Canceled (user decision 2026-11-04: the kicks stay as they are;
rumble moved to D09C).
Dependencies: D12E1.** Scoping found the finisher spec stale (D12E1 revision 2
replaced the alternating front kick with a single left-leg roundhouse) and the
reaction 84 shove untraced. Original scope, from
[note 381](documentation/381-d12e-third-person-kick-research.md) section 6:
a heavier third kick in a chain (a roundhouse keyed from 114's strike pose,
about 520 ms, hit-pause about 83 ms); knockback and stagger through the game's
own enemy reactions (trace what selects reaction 84, the original kick's
shove; never a host shove that bypasses collision); a draw-only shake of the
struck enemy; gamepad rumble on a hit; optional short magnetism if D12E1 play
shows near misses. Each piece judged with the user; Vanilla and ORIGINAL
unchanged.

### D12E3 - Third-person kick redesign

**Status: Done (user-accepted 2026-12-23; [note 680](../documentation/680-d12e3-two-kicks.md),
options [note 679](documentation/679-d12e3-third-person-kick-options.md)).
Dependencies: D12E1.** The user reported the third-person kick's foot turning
upside down; the timing and play are right. Research and visual options first,
then build the chosen kick.

- Acceptance: the boot never turns against the shin beyond a natural range;
  the user accepts the look in game, from behind and from the side; timing, hits,
  chaining, first person, KICK: ORIGINAL and Vanilla unchanged.
- 2026-12-23: cause measured (the reference foot rotation applied in full over
  hips at 0.7; the ankle spins 88 degrees about the shin). Five replacements
  solved on Duke's skeleton at the runtime's key times and shown on an
  interactive page. No code or build change; not yet seen in the running game.
- 2026-12-23: the user chose A and B, mixed. Clips 51 (angled boot) and 52 (big
  boot, 1 in 10, never twice running); jump kicks fixed to show the kicking leg.
  Checked offscreen in the game (note 680). Open: the user's look and feel.

2026-12-23: user accepted.

### D12F - First-person kick speed in third person

**Status: Done (user-accepted 2026-12-23; [note 681](../documentation/681-d12f-charge-kick-research.md),
[note 684](../documentation/684-d12f-running-kick-check.md)). Dependencies: D12E3.**
The user wants to charge enemies while shooting and kicking in third person as in
first person; today each kick caps Duke at the walking pace.

- Computed: held kicking runs at about 32 percent of first person's speed.
- Recommended: lift the cap while running and give the support leg a hop timed to
  the kick. First step: the kick over the live run.
- Acceptance: travel within 3 percent of first person, no visible foot slide, both
  kick styles, standing and walking kicks, first person and Vanilla unchanged.
- 2026-12-23: option A solved on Duke's skeleton over his recorded run, 112 cases:
  the planted boot moves at most 0.3 units an update. Measured live: 1000 units a
  second with kick held against 2955 in first person, and the stutter is confirmed.
  The planned fixed 485-unit step does not fit the leg; the boot now locks to a
  floor point within reach. Flat ground only; no game code changed (note 684).
- 2026-12-23, built: the user picked the option A page's own motion, with the hips
  dropping and springing on each hop. `tp_kick_hop.inc`; the walking-pace cap is gone.
  Third person holds 2961-3003 units a second with the kick held (first person 2963 and
  2998); a planted boot stays within 5.2 units of its floor point in 444 live checks,
  slopes, steps, walls and hits included. Sideways and backward keep the live run on the
  right leg.
- 2026-12-23: user accepted.

### D12F1 - Third-person flying kick review

**Status: Done (user-accepted 2026-12-23). Dependencies: D12F.**
The user cannot turn the camera to see a kick in a jump and asked whether its boot is
upside down, as the kick's was before D12E3.

- 2026-12-23: in-game pictures from the front and both sides, standing and running jump,
  angled boot and big boot. In all of them the sole faces the target and the toes point
  up. Six of them, and one jump in five steps, are in the running kick artifact.
- Free look ends when Duke leaves the ground (`inspect_ok`, the D10E scope), so the
  pictures came from a temporary test build with that limit lifted; not kept.
- For the verdict: in a standing jump the right leg hangs straight, the jump's own pose;
  in a running jump it trails.
- Acceptance: the user accepts the look, or names what to change.
- 2026-12-23: user accepted as it is; no code changed.

### D12G - Third-person crouched kick

**Status: Done (user-accepted 2026-12-24; [note 686](../documentation/686-d12g-crouched-kick-options.md)).
Dependencies: D12E3, D12F. Related: D12A, D08K (crouch).**
Kick while crouched in third person, much as first person already does. An artifact with
animation options comes first; nothing goes into the game before the user approves one.

- First step: check what the kick does today while crouched and crouch-walking, in both
  views, then show crouched kick animations on Duke's own skeleton in an artifact.
- Acceptance: the user approves the animation before it is built; Duke stays low through
  the kick, also under a low ceiling and while crouch-walking; hits, reach and sound match
  the first-person crouched kick; standing, running and jump kicks, first person and
  Vanilla unchanged.
- 2026-12-23: measured live: third person refuses every kick while kneeling or crouch
  walking; first person kicks normally at full crouch-walk speed. Four options solved on
  Duke's skeleton (kneeling boot, low angled boot, rising boot, floor sweep), kneeling,
  crouch walking and running low, all under the crouch hull. Recommended: the kneeling
  boot. Not run in the game; no game code changed.
- 2026-12-23, built: the user chose the kneeling boot. Clip 53 and `tp_kick_low.inc`;
  the right leg stays still when kneeling and plants its boot under each strike when moving.
  Offscreen: full crouch pace with the kick held (630 walking, 2949 running), planted toe
  within 4.5 units, first contact as in first person. CROUCH MODERN only. Not
  covered by the tests: slopes and steps, a real low ceiling.
- 2026-12-24: user accepted.

### D14 — Widescreen, FOV and visibility

**Done (user-accepted 2026-10-01).** Modernized opens in true widescreen (default
16:9; `run.py --widescreen off|16:9|16:10|21:9|auto`), rendered natively wide
with the original projection, so nothing is stretched. TTK's portal root
rectangle is widened so the revealed columns are drawn, the D11B near clip runs
in third person for near walls, and the status bar sits in the wide corners
(restored after it draws, so saves and 4:3 never see it). Movies and 2D menus
stay 4:3. The broken preview came from `nw_hud_corners`, which shifted world
polygons. Vanilla and `off` are unchanged. See
[the D14 notes](documentation/76-d14-widescreen-first-pass.md).

Explicit user priority: widescreen support. Render a wider view without stretching actors. Correct aspect, FOV, HUD anchoring, menus and room/portal visibility; define how original movies and fixed compositions are framed.

**Acceptance:** 4:3 and 16:9 pass representative indoor/outdoor tests without geometry popping at the added edges, misplaced aiming or stretched UI. Additional aspect ratios may remain explicitly unsupported.

### D14A - Implement first-person field-of-view control

**Status: Done (user-accepted 2026-10-28). Dependencies: D11, D14. Related: D11B, D12, D36.**
Investigate camera projection and widescreen support before adding a menu
setting. Establish the current first-person FOV and the horizontal/vertical
degree convention; implement a configurable value that changes real projection,
not image stretching. Preserve the current view exactly as the default. Scope
to first-person gameplay, leaving third-person cameras, scripted shots, menus,
FMVs and Vanilla unchanged.

Provide a temporary developer control. Verify aiming alignment, visibility and
portal/object culling, near clipping, widescreen behavior, first-person weapons,
held items and arms across a practical range. Include view transitions and
high-refresh replay. Read the accepted D36 audit and preserve its ownership
boundaries and regression requirements; D36G-L remain separately unselected.
Recommend safe slider limits from actual results. Document limitations and the
configuration interface for D19X, including units, default, limits, validation,
live application, and persistence integration points.

Acceptance: measured baseline and declared degree convention; observable real
projection changes; current default preserved; unaffected camera/presentation
modes verified; practical-range evidence for aim, culling, clipping, widescreen
and first-person presentation; safe range and menu-facing contract documented.

Intake source finding: `first_person.inc` defaults to GTE H=256
and accepts cached developer-only `DNTTK_FP_PROJECTION=160..386`. This is neither
a saved degree setting nor evidence that its entire range is safe. The source
comment's approximate 64-degree width is not a measured display convention.

Candidate: session-only `fov [60..90|default]` console control and
`DNTTK_FP_FOV` launch override, horizontal degrees at 4:3. Nominal default 64
preserves H=256 exactly. Replay snapshots carry projection; a scoped correction
prevents native interaction limbs disappearing under the wide-FOV proximity fade.
Build/native controls/input/aim/near suites pass. Private 4:3/16:9/21:9 captures,
60/120-setting replay and D36 held-item/interaction checks are documented in
[note 296](documentation/296-d14a-first-person-fov.md), including failed harness
attempts and remaining visual/campaign coverage. D19X remains unselected.

### D14B - Decouple first-person weapon presentation from world FOV

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependency: D14A foundation. Related: D12, D36G/H/I/J/K, D19X.**

User reports that adjustable world FOV looks excellent, but increasing it makes
first-person weapons and arms too small and incorrectly positioned. Reproduction:
load player UI slot 4, use `dnmonsters` and `dnstuff`, set `fov 90`, and cycle
through weapons. This is user-reported evidence; the intake did not launch the
game or independently reproduce it. When selected, identify the saved scene and
use private save/card copies; slot numbers alone are not stable scene identities.

Investigate how world FOV affects weapon and arm geometry. Establish whether
projection alone explains the size/placement change or whether existing placement
calculations also contribute. Read the accepted D36 presentation audit and the
D14A implementation/evidence before choosing an approach. Use the accepted
presentation at original world FOV (H=256, nominal 64 degrees at 4:3) as the baseline.

Implement a separate first-person weapon/arms projection, or an equivalent
renderer-appropriate correction, preserving their intended apparent size and
screen placement as world FOV changes. Identify geometry by reliable semantic
ownership, including weapon attachments and muzzle flashes across costumes and
shared-skeleton paths. Resolve held-item and interaction-arm boundaries explicitly;
preserve native world-space contact and occlusion where appropriate. Avoid
per-weapon placement adjustments unless investigation demonstrates their necessity.

Preserve Duke's natural world-space body/legs, third-person rendering, animation
events, environmental lighting and intentional effects. Preserve crosshair
alignment/targeting, projectile trajectories, hit behavior, nearby-wall clipping,
and the accepted world-FOV improvement. Keep Modernized scope and Vanilla intact.
Carry any presentation state correctly through high-refresh replay, load and
view transitions; do not alter gameplay matrices merely to reframe the viewmodel.

Acceptance: verify every weapon slot, including alternate/upgraded variants,
across the supported world-FOV range (currently 60-90, plus original/default).
Compare matched captures of apparent size and placement to the original-FOV
baseline. Cover idle, fire/recovery/reload where applicable, muzzle flashes,
switching, look up/down, standing/crouching and nearby walls, relevant aspect
ratios, first/third-person transitions and 60/120 replay. Include native body/leg
and lighting/occlusion regressions and distinguish observed results from user
acceptance. Report shared-skeleton or render-pipeline limitations and any
necessary per-weapon exceptions with evidence.

A future standalone HTML comparison artifact may help the user approve the
weapon presentation. Create it only when requested; no artifact is requested by
this intake. Use plain locally opened HTML, like the ttk-fonts document, without
a web server. The original backlog intake authorized no weapon design, code, build or
playtesting. The user subsequently selected D14B on 2026-10-28.

Accepted result: DisplayHand/DisplayArm meshes and attached equipment use local H=256,
while the world keeps the selected FOV. Original framing, grips, UV/depth and
lighting are preserved without per-weapon retuning or gameplay-matrix changes.
Build, native controls/input/aim/near suites and private multi-weapon/aspect,
interaction and replay samples pass within the limits in
[note 297](documentation/297-d14b-weapon-projection.md). User confirms the arms
are solid and accepts D14B, with documentation/implementation commit and push
closeout authorized. D14C separately records the leg-view concern; it is Todo.

### D14C - Investigate first-person leg presentation across world FOV

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D14A, D14B (Done). Related: D36J/K, D12A/B, D08K.**

User accepts D14B's arms but reports an uncertain view alteration involving
Duke's legs. Investigate before choosing any correction. First compare FOV 60,
original/default and 90 from the same private save, position, camera pitch,
stance, lighting and animation phase. Identify ordinary body/legs separately
from Q quick kick and native door kick; do not assume the report concerns a
specific one of those paths or that all should use the weapon projection.

Bounded intake research: source inspection confirms Body and Kick are excluded
from D14B's fixed projection. Ordinary legs retain native poses/world depth;
quick kick has separate camera-relative presentation and viewmodel depth but
still uses world H. Existing D14B default/90 downward-look captures show changed
leg presentation, but differing animation/lighting states prevent a controlled
diagnosis. No new FOV 60/90 comparison or game launch was performed. This is a
source finding and limited existing-image observation, not a confirmed cause.

When selected, read the accepted D36 audit and D36J implementation first.
Trace projection, eye/body relationship, near-plane and joint admission, depth,
proximity fade, pose and replay ownership. Distinguish expected perspective
changes from unwanted deformation, popping, overlap or apparent camera movement.
Recommend an evidence-backed correction only if needed, preserving natural
world-space body contact and the accepted D14B weapon/arm presentation. Avoid
blanket fixed-FOV legs or camera changes without demonstrating their necessity.

Acceptance: report the actual cause or explicitly unresolved hypotheses with
matched 60/default/90 evidence. Verify any selected correction standing,
crouched, walking/running, jumping/landing, looking down and through pitch
changes, plus Q and door kick where relevant. Cover supported aspects, 60/120
replay, costume mappings, view/load transitions, nearby floors/walls, lighting
and occlusion. Preserve kick reach/damage/timing, gameplay matrices, third
person and Vanilla. Separate observed results from user visual acceptance.
The intake authorized no implementation, build, new art or further research.
The user selected D14C on 2026-10-28. Matched geometry traces establish expected
world-projection framing; native per-joint shading was reapplying faded brightness
at wide FOV. The candidate corrects that register within the verified limb draw,
preserving projection, camera, pose and gameplay. Build/native suites and bounded
private visual/replay checks pass. See [note 298](documentation/298-d14c-leg-fov.md)
for evidence and limits. The user accepted the result and authorized lock-in
and commit/push closeout on 2026-10-28.

### D14D - Correct sky artifacts at wider first-person FOV

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D14A, D17O, D17R/R1/R2 (Done).**

User selected immediate investigation and implementation. Report: current UI
slots 2, 5 and 6 show sky artifacts, especially at the left/right at FOV 80/90.
Compare private copies at default/60/80/90 and trace the earlier widescreen
coverage, native sky layers, clipping and replay paths. Prefer coverage driven
by the actual view projection and aspect over restricting the accepted FOV.
Keep original art, gradients, cloud motion, world visibility and Vanilla intact.

Acceptance: matched reported-scene captures and yaw/pitch motion at 4:3, 16:9
and ultrawide; preserve default FOV and third person, load/view transitions,
60/120 replay, prior sky fixes and packet-budget behavior. Add focused native
regressions for the proven cause. Distinguish sampled verification from user
visual acceptance. User confirms all working and authorizes lock-in and
closeout on 2026-10-28.

Accepted result: the partial sky backdrop now adapts to actual render H as well as
aspect. Matched side seams are removed; build, sky/near tests and bounded
private 4:3/16:9/21:9 and replay sweeps pass. User playtest is accepted.
See [note 300](documentation/300-d14d-adaptive-sky-fov.md) for evidence and limits.

### D14F - 90-degree default and 120-degree maximum world FOV

**Status: Done (user-confirmed 2026-10-30: DISPLAY slider, default 90; re-verified 2026-10-29). Related: D14A, D14B, D19X.**
Inspect and retain the existing FOV convention. Fresh/unset defaults become 90; explicit saved preferences survive. Retain minimum; update slider, validation, persistence and descriptions. Preserve fixed weapon/hand presentation.

Implemented in commit afd4ad6 ([note 317](documentation/317-d14f-fov-settings.md));
the "none at registration" lines here were stale. Re-verified 2026-10-29:
C++ default 90, range 60-120 (`first_person_fov.h`); OPTIONS > DISPLAY slider
60-120, default 90, one-degree steps; launcher and profile fallback 90 with
explicit saved values kept; Vanilla still forces 64; manual matches; Python
profile suite 111 tests pass. Visual coverage at FOV 64/90/120 came from the
D17AM3 sweep (note 326). Remaining: the user's in-game check of the slider
and default.

### D14G - Holstered swimming arms look disembodied in first person

**Status: Done (user-accepted 2026-11-01). Dependencies: D11E, D36H4, D14B, D08O5.** User: in
first-person swimming with the weapon holstered the arms looked disembodied,
as if wrongly projected. Read note 257 (D36) and notes 305/306 (D36H5) first.

Intake research (2026-11-01, private slot-2 moat copy, first person, 60 Hz,
offscreen; `recomp/analysis/d08o5/shots/sheet.png`, local only): holstered
underwater idle and strokes showed no arms in the sampled frames. During
surface strokes, separate forearm/sleeve and hand pieces appear low on the
screen with no shoulder, upper arm or torso connecting them. Source lead:
the D36H4 unarmed rule in `first_person.inc` (`ra == 0x80034c6c`) claims
the spine/torso parts and unarmed arm parts 10-15 as `Body` (world clipping
admission plus the 120-unit screen-down framing). It only runs for the Ground,
Committed, Fall and Jetpack actions, not `PerspectiveAction::Swimming`. So
swimming holstered arms keep native ownership while the D11E eye is
root-anchored inside the pitched swim body. These are world-projection
limbs; the D14B fixed projection (DisplayArm/DisplayHand) applies only to
armed display arms, so a high-FOV projection miss is possible but unconfirmed.

Scope: identify the actual owner of each visible piece per stroke phase
(surface 122-126, underwater 127-130/133), then give holstered swimming arms a
connected, intentional presentation: either an arm chain connected from the
shoulder (D36H5 contact-arm design) or hidden at the eye where the stroke
cannot be shown plausibly. Check the default and maximum world FOV, 120 and
180 Hz, the D08O5 draw into the armed swim pose, and the D36K backpack hide.
Armed swimming, land, flight and Vanilla unchanged. Report findings before a
design choice if more than one option fits.

Work log 2026-11-01: joint sampling confirmed the cause. At the surface the
shoulders sit at the eye plane, so the native cull dropped upper arms (and
often forearms) and kept hands/cuffs; looking down puts a shoulder joint
near screen center, ruling out plain Body admission (open shoulder ends).
Holstered swimming now uses the accepted D36H5 contact rig unchanged (native
hands, eye-anchored shoulders, authored elbow pole); a drawn weapon keeps its
display arms. Native controls/aim/near pass with a new swim group (mutation
checked). Live 60/FOV 90, 120 Hz and FOV 120: connected arms from the screen
edge, D08O5 draw, restow, private save/load, dive; replay zero failures.
Limits: one moat route, default costume. [Note 346](documentation/346-d14g-swim-contact-arms.md).

Accepted 2026-11-01. User accepted. Closeout,
commit and push authorized.

### D14G1 - Swim ascend/descend: arms judder and legs show in first person

**Status: Done (user-accepted 2026-11-19). Dependencies: D14G, D36J5, D11E1.** User (2026-11-19):
when swimming in first person, Duke's arms judder on the initial Space or Ctrl
press to ascend or descend; this is the only time his legs become visible while
swimming, and near a boundary such as a wall they can appear at the torso
cut-off completely disembodied, at worst even backwards.

Scope: first the arm judder on the initial Space/Ctrl press (holstered contact
rig D14G and armed display arms), then the leg appearance in that phase
(D36J5 shared swim legs: draw-only setback, torso hidden). Read notes 257,
305/306, 311 and 346 first. Game-wide presentation fix (no per-level data);
swim movement, third person, reflections and Vanilla unchanged.

Work log 2026-11-19 (Needs playtest, [note 515](../documentation/515-d14g1-swim-ascend-descend-presentation.md)):
the judder was the underwater body pitch written straight to +/-900 (often a
1800-unit flip from the last thrust) in one update, turning the skeleton about
the root-anchored eye; the holstered contact hands follow it. The drawn pitch
now eases (stateless, half the gap, at most 96 per pass) while the thrust's
stack copy takes the target, so travel is not delayed. Legs: hidden underwater
(native mode 5) in first person; a hip-clearance setback was tried and did not
help (the thigh mesh, not the hip origin, showed). 180 Hz lab: largest hand
step at the press 2125-2508 -> 106-180 view units; no disembodied thighs in
matched stills. Python tests OK; controls/near tests do not link on this tree
(pre-existing). Needs the user's look on the real screen.

Checkpoint 2026-11-19: the user accepted this part; committed
locally (not pushed). Revision 2 (Needs playtest, note 515 section 5): surface
swimming beside a wall (player UI slot 9 video) - the native camera solver
pulled the eye 180 down and back toward the pivot when looking down, behind
Duke's own hips. The surface swim eye now takes its requested position (the
D36H9 path), and surface legs use the ladder hip clearance with a 240 margin,
hidden for a backstroke the setback cannot clear. Slot 9 copy at 180/60 Hz: no
displaced eye, no shorts in view.

Accepted 2026-11-19. User accepted. Closeout,
commit and push authorized.

### D14H - Jetpack first-person arms: FOV-independent viewmodel projection

**Status: Done (user-accepted 2026-11-02). Dependencies: D14B, D14G, D36K1, D11F.** In first-person
jetpack flight Duke's disembodied arms do not appear to use the safe
viewmodel projection introduced with the wider field of view. Review the arms
during flight and give them the same projection.

Initial research: the D14B note
([note 297](documentation/297-d14b-weapon-projection.md)) records that
jetpack's unarmed arms retain world projection (only `DisplayHand` and its
connected arm chains are FOV-independent); D14G already moved holstered
swimming arms onto the fixed projection, and D36K1
([note 273](documentation/273-d36k1-jetpack-arms.md)) owns unarmed jetpack
arm continuity. Follow D14G's approach; read the D36 audit and the D36H5
notes (305/306) first, per AGENTS.md.

**Acceptance:** jetpack arms (unarmed and armed, every flight pose and lean)
keep the same size and framing at every world FOV, with no disembodied or
clipped segments; ground, swim and other arms unchanged; the user's playtest.

Work log 2026-11-02: cause confirmed. D36K1 claims empty-handed flight arms as
`Body` (world projection) while flight legs and armed display arms use the
fixed H=256 projection; since FOV 90 became the default (H=160) the arms draw
at about 62% of their accepted framing (36% at FOV 120), shrinking toward the
center and exposing open upper-arm ends when looking down. New owner
`FlightArm` keeps Body's world depth/clipping/fade and takes the fixed
projection; armed flight was already correct. Native suites pass (flight
group and D14B packet group extended). Live slot-8 LEVEL05 flight, FOV
60/90/120 at 60 Hz and FOV 120 at 120 Hz: identical arm framing at every FOV,
connected with the legs, armed unchanged; replay zero failures. Limits: one
route, default costume, corner slices at steep pitch as in D36K1.
[Note 358](documentation/358-d14h-jetpack-arm-projection.md).

Revision 2 (2026-11-02), after the user's first look: the arms did not move
with Duke when turning left and right quickly, nor did his whole body, and
crouching likely the same. Gameplay heading already follows the
mouse each game update; the late camera turns each redraw while Duke's
skeleton is interpolated at 30 Hz, so his body trailed fast turns. Late
first-person redraws now draw Duke alone through his interpolated yaw at the
late pitch (equivalent to turning his whole body to the mouse yaw), in every
first-person state, holstered or armed. Fixed-offset redraw test at 120 Hz:
old build swings arms/legs, new holds them; replay zero failures; native
suites pass. Needs the user's live turn playtest.

Accepted 2026-11-02 (revision 2). User accepted. Closeout, commit and push
authorized.

### D35 - Comprehensive first-person camera transition audit

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D11, D11E, D11F, D10B.

**Closeout:** User accepts the first-person work and explicitly closes the overarching D35 job. D35K bounded research and D35K2 toilet use are accepted. D35 remains the category for future reported first-person drops: open a focused child job, reuse notes 222/233-239, and investigate the actual event before widening support. No campaign sweep or next job is started. Unplayed routes remain evidence limits, not a claim of exhaustive certification. D35N1 is a separate missing-voice report and remains Todo.

Historical research scope follows; accepted child-job statuses above supersede the original planning language.

Research, documentation and planning only. Trace every discovered direct and
indirect perspective entry point across camera ownership, animation/state,
input, rendering, scripts and world lifetime; distinguish code-confirmed,
user-reported and suspected events. Verify accepted swimming/jetpack support
and existing settings before proposing work. Doors and mirror interactions
were explicitly added by the user during the audit.

**Deliverable:** [Note 222](documentation/222-d35-first-person-audit.md), including
source inventory, action matrix, configuration architecture, dependencies,
risks, acceptance criteria and implementation order. D35A-D35N below are
independent Todo jobs; none is started by delivering this research.

**Acceptance:** source findings are reviewable and evidence limits explicit;
existing features are not duplicated; new jobs have current/desired behavior,
source references, perspective policy, dependencies, reproduction/tests and
regression criteria. Campaign event tracing remains explicit work rather than
an unsupported claim of complete gameplay coverage. No gameplay, camera,
animation or settings edits, commit or push are part of this research result.

### D35A - Shared action-perspective policy and persistent Advanced Settings foundation

**Status:** Done. **Dependencies:** D35.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** Presentation eligibility and fallback are embedded in first_person_update/state; global VIEW persists, but no action view choices exist. Launcher text still incorrectly says swimming/jetpack force third person.

**Desired result:** Centralize presentation-only action classification, capability, effective view and reason without changing current action support. Preserve global view, third-person behavior and safety guards. Provide shared enum validation/menu-row helpers and replay-safe state; correct stale launcher wording.

**Perspective/configuration:** No inert user-facing action rows. Define first / legacy-third schema contract for the action jobs; defaults must preserve existing global view and current supported FP behavior.

**Source references:** recomp/src/ttk/first_person.inc:first_person_update; modern_controls.cpp:state, camera_world_reset, RenderState; pc_input.cpp:camera_action; game_menu.cpp:make_screens/apply_live/write_settings; player_profiles.py:validate_controls/load/absorb_camera_state; run.py.

**Reproduction and tests:** Compare current action matrix before/after refactor using private fixtures; profile migration, malformed values, side-file merge, menu cancel/confirm, reset and relaunch; P during temporary fallback; replay snapshots.

**Acceptance:** Existing supported/unsupported actions retain behavior; presentation cannot grant movement/aim/fire; one resolver explains effective view; preference remains intact across reset; settings helpers integrate existing atomic persistence; stale text corrected.

**Regression risks:** Accidental state() side effects, stale replay workers, schema loss, rewriting VIEW, broadening owner/identity permissions.

### D35B - Swimming perspective option using accepted first-person swimming

**Status:** Done. **Dependencies:** D35A, D11E.
**Accepted:** [Note 224](documentation/224-d35b-swimming-perspective.md).
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** D11E supports surface/dive/underwater FP. SWIMMING selects pace only; no temporary legacy perspective option.

**Desired result:** Reuse D11E eye and weapons. Add independent swim presentation choice; mantle exit remains governed by mantle policy.

**Perspective/configuration:** SWIMMING VIEW: First-Person / Legacy Third-Person, default First-Person when global FP is selected; persist and apply live.

**Source references:** recomp/src/ttk/first_person.inc:first_person_swimming/first_person_anchor; modern_controls.cpp:state swim_eye; game_menu.cpp; player_profiles.py; documentation/216-d11e-first-person-swimming.md.

**Reproduction and tests:** Private surface and underwater saves in two levels; dive/resurface/holster/fire; switch view and setting in water; water-to-mantle boundary; both pace modes; pause/load/relaunch.

**Acceptance:** FP reproduces accepted D11E behavior; legacy shows accepted third-person swim and returns to current global view on exit; no pace/physics changes; no false claim that mantle support ships here.

**Regression risks:** Water-plane crossings, equip-bit transient, double shoulder compensation, legacy view accidentally forcing FP on exit.

### D35C - Jetpack perspective option using accepted first-person flight

**Status:** Done. **Dependencies:** D35A, D11F.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** D11F retains FP across Modern/Classic/EDuke32 flight. JETPACK chooses movement/fuel scheme, not perspective.

**Accepted:** Live, persistent JETPACK VIEW with First Person / Third Person labels. User accepted and explicitly authorized closeout. [Note 225](documentation/225-d35c-jetpack-perspective.md) records verification and coverage limits.

**Desired result:** Add independent flight presentation choice without changing flight, fuel, platform hovering or reflected flames.

**Perspective/configuration:** JETPACK VIEW: First-Person / Legacy Third-Person; default First-Person under global FP; live and persistent independently of next-launch flight scheme.

**Source references:** recomp/src/ttk/first_person.inc:first_person_anchor; modern_controls.cpp:jetpack_flying_early/state jet_eye/settle; jetpack.inc; game_menu.cpp; player_profiles.py; documentation/220-d11f-first-person-jetpack.md.

**Reproduction and tests:** Two levels, all three schemes; J start/off, takeoff/landing, fuel exhaustion, flight save/load, water/contact interruption, platform descent and mirror flames; switch perspective while airborne and relaunch.

**Acceptance:** FP retains accepted transition bridges; legacy returns gracefully after off/fall/landing; movement/fuel/root and audio remain unchanged; setting persists and global third person wins.

**Regression risks:** One-frame pack-cleared pose, previous-mode-10 landing, stale floor/hover state, reflection flags and replay.

### D35D - First-person push/pull and grab presentation

**Status:** Done (user-accepted 2026-10-24). **Dependencies:** D35A, D08T3, D08T7.
**Accepted:** [Note 226](documentation/226-d35d-first-person-push-pull.md). Stable body eye, native hands and saved First Person / Third Person choice; user accepted and explicitly authorized closeout.

**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** Holstered pushable 119..121 in 0/0 explicitly yields the eye to avoid the object face.

**Desired result:** Implement stable eye/interaction hands with object-face clearance through alignment, grab, continuous push/pull and release. Keep native movement lanes and input restrictions.

**Perspective/configuration:** PUSH/PULL VIEW: First-Person / Legacy Third-Person; accepted modern orbit as legacy, FP default once supported.

**Source references:** recomp/src/ttk/push.inc:push_state_early/push_manual; first_person.inc:first_person_update; pc_input.cpp:push_owned pad bridge; documentation/208-d08t3-manual-push-pull.md.

**Reproduction and tests:** Private alley dumpster plus later-era Duke-symbol block; grab from both directions, travel to limits, release/regrab, obstruction, E-to-mantle and weapon redraw; camera pitched/turned near face.

**Acceptance:** No third-person frames in FP through complete interaction; eye never inside block; hands read correctly; original displacement, limits, fire suppression and redraw preserved; legacy and global-third routes match baseline.

**Regression risks:** Camera-relative push direction feedback, face clipping, free-push lanes, weapon restoration and object ownership.

### D35D1 - First-person push/pull: a steady grab, not the native turn-and-shove arms

**Status: Done (user-accepted 2026-11-02). Dependencies: D35D, D36D, D36H5, D08T3.** Fixture: the
player's UI slot 12 (pushable block nearby; test on private copies only). In
first person, pushing the dumpster shows Duke's arms going through the
third-person push animation, where he turns around and shoves with his back;
it looks good in third person but in first person the arms flail. The user
wants a stable first-person grab: Duke has hold of the object in front of
him, with no turning or twisting, for push, pull, grab and release.

Initial research: D35D ([note 226](documentation/226-d35d-first-person-push-pull.md))
anchored the eye for push/pull (anims 119/120/121) but kept the arms native at
world depth (D36 audit, [note 257](documentation/257-d36-first-person-presentation-audit.md),
push row). Start from the D36H5 contact-arm design and repair guide
([note 305](documentation/305-d36h5-contact-arm-rig.md),
[note 306](documentation/306-d36h5-interaction-arm-coverage.md)); identify the
actual presentation owner per frame before changing anything. Third person
keeps the native animation.

**Acceptance:** in first person, grab, push, pull, reversal and release show
both hands steadily on the object (slot 12 and the other accepted push
fixtures, slots 5 and 8), at 120 and 180 Hz; third person and push physics
unchanged; Vanilla unchanged; the user's playtest.

Work log 2026-11-02: owner confirmed as the D36H5 contact rig (Push), whose
targets were the native 119/120 hands; in Duke's body frame they sweep several
hundred units and the native shoulders swap sides. New first-person grip
(`push_grip`, first_person.inc): hands on the held object's near face from its
push box (85-unit inset, chest height under the top edge, 150 each side within
its width), rotations from the native grab-121 hold mirrored for both sides,
fingers pitched up; arms solved by the existing rig. 119/120 grip fully, 121
blends by nearness to the hold; `push_letgo` (render-replay snapshot) keeps the
grip through the release's replay of 121 until its let-go phase, removing a
grip-drop-grip dip. `DNTTK_FP_PUSH_GRIP=native` compares. Animation, physics,
eye, third person and Vanilla unchanged. Native controls (new D35D1 group,
both costumes), near, aim and input suites pass. Private runs: slot-12
dumpster at 120/180 Hz (with mid-grip save/load; replay 0 failures), native
comparison, third person, archived D35D LEVEL06 symbol blocks at 120/180 Hz.
Board slots 5 and 8 no longer hold push scenes; the archived D35D fixtures
stood in. Not rerun: LEVEL01 box, LEVEL05 movable dumpster. Executable
`84fa6e7fb6966343175c03307c1ef20339b2ceafb32d9a2568cde07a6cc69e77`.
[Note 359](documentation/359-d35d1-first-person-push-grip.md). Needs the
user's playtest.

Revision 2 (2026-11-02), after the user's first look: functionally correct,
but the arms appeared to vibrate. Cause: in
120/180 Hz redraws the eye (and objects, Duke's joints) are interpolated
between 30 Hz game ticks, but the grip was anchored to Duke's last-tick
position (+4..+12); traced in redraws the eye ran up to 29 units ahead of it,
so the hands stepped against the view while pushing. Turning added a second
mismatch: D14H draws Duke through the body camera while the object uses the
late camera. The grip now anchors to the interpolated eye and, in late
redraws, is placed through the late camera (new `replay_late_rotation`). In-draw
trace: hand screen position constant across push redraws; still-hold hand
moves with the world within about 0.2 px. Suites pass; slot-12 route at
180 Hz, replay 0 failures. Executable
`6872f692f956bd70fda32c29c9fc099246cdbb3e878f0c5d7ee09489f3946bab`.

Accepted 2026-11-02 (revision 2). User accepted. Closeout, commit and
push authorized. Follow-up D17AY recorded for draw-time reads of tick-rate
state.

### D35E - First-person ladder climbing lifecycle

**Status:** Done. **Dependencies:** D35A, D08J3, D08U, D08J1.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** Attached ladder and top mount use camera-only orbit; traversal policy suppresses FP, including mount/exit transfers.

**Desired result:** Implement comfortable panel-relative eye across ground/airborne/top entry, climb, bottom hang, drop and top/bottom exits; retain look without rotating collision or root motion.

**Perspective/configuration:** LADDER VIEW: First-Person / Legacy Third-Person; centered accepted orbit for legacy.

**Source references:** recomp/src/ttk/modern_controls.cpp:climb_state_early/mantle_state_early/traversal_state_ready; ladder_top.inc:ladder_mount_early/ladder_bottom_hang; pc_input.cpp:traversal pad bridge.

**Reproduction and tests:** Historical alley slot-5/slot-6 routes using verified private copies; top mount, floor-level and high-bottom ladder, enemy at top, failed grab, Space drop and save on rung; check transfer 147/148/156/207/210/211.

**Acceptance:** Full ladder lifecycle remains FP when requested; safe near-panel eye and readable hands; no lost movement or unexpected view frame during shared transfer states; existing top-exit enemy handling and third person unchanged.

**Regression risks:** Transfer classification shared with poles/hangs, top-exit wall penetration, auto shoulder return and held-input direction.

**Accepted evidence:** [Note 227](documentation/227-d35e-first-person-ladders.md). LADDER VIEW, stable eye, native hands, guarded mount/drop bridges; build/native suites and 94 profile tests pass. Private lifecycle and menu checks recorded; user accepted and explicitly authorized closeout.

### D35F - First-person chain, pole and pole-class lamppost climbing

**Status:** Done. **Dependencies:** D35A, D35E, D08J5.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Accepted behavior:** Pole-class 0x400 attached objects retain first person through shared catches 147/148, transfer 154, climb 192..195 and exits 191/196. CHAIN/POLE VIEW also offers the existing third-person orbit. Lampposts are classified by object flags, not scenery name.

**Desired result:** Provide axis-aware eye and hand placement during climb/circle/top mount/descent/drop. Adapt view-relative input interpretation without altering native attachment.

**Perspective/configuration:** CHAIN/POLE VIEW: First-Person / Legacy Third-Person.

**Source references:** recomp/src/ttk/pole_climb.inc:pole_axis/pole_mount; ladder_top.inc:pole_sidestep_ready/pole_view_from_front; modern_controls.cpp:climb_state_early/mantle_state_early; pc_input.cpp:1198.

**Reproduction and tests:** Private historical slot-3 chain, another pole and confirmed climbable lamppost if present; circle both ways with held A/D and mouse look, top mount, lower floor, no-floor drop, top exit and failed catch.

**Acceptance:** FP remains stable and clear of column; input never reverses unexpectedly on view-side change; mount/descent positioning and native exit logic preserved; list unlocated object variants honestly.

**Regression risks:** Front/back A/D latch, 225-unit axis offset, mount half-turn comfort, phantom upper-floor exit and pole/ladder transfer ambiguity.

**Accepted evidence:** [Note 228](documentation/228-d35f-first-person-poles.md). Build, native suites and 95 profile tests pass. Two private chain types, top/airborne catch, circle/look, descent/exits/drop, save/load, menu and Third Person comparison checked. User accepted and explicitly authorized closeout. Separate solid-pole/lamppost and natural no-floor-bottom coverage are not claimed.

### D35F1 - Chain disappears near the top while climbing

**Status:** Done. **Dependencies:** D35F.

**Accepted:** [Note 231](documentation/231-d35f1-chain-visibility.md). The attached chain spans rooms; it now receives its own native draw when its owning room leaves the visible list. Both perspective choices, upper exit, descent, Ctrl drop and replay checked. User accepted and explicitly authorized closeout on 2026-10-25.

**User report (2026-10-25):** Load current UI slot 10, climb up the chain,
and the chain disappears as Duke gets closer to the top. The user requests
that this be fixed later. This entry is backlog only; no investigation,
fixture capture, gameplay edit, build or launch is authorized by recording it.

**Desired result:** Keep the chain visibly coherent as Duke approaches and
reaches its top, without breaking first-person presentation or climbing.

**Reproduction and investigation when selected:** Copy the then-current
slot-10 save into an isolated test directory and verify its identity against
the reported location. Trace where the disappearance starts while ascending;
compare First Person / Third Person, looking up/down, descent and the top
exit. Establish the cause from rendering/camera evidence before choosing a
fix; no cause or specific culling failure has been established.

**Acceptance:** The reported chain remains visible where it should be through
upper-chain approach and exit; no new visibility-through-walls artifacts;
chain movement, attachment, drop/exit and other traversal stay intact.
Compare both action perspective choices and preserve Vanilla. Record verified
coverage and any remaining limits, then present the result for user playtest.

### D35G - First-person mantles, ledge hangs and water climb-outs

**Status:** Done, user-accepted 2026-10-24. **Dependencies:** D35A, D35E, D08V, D08X, D08T8.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Accepted implementation:** MANTLE VIEW keeps the eye and native hands through ledge hangs, shimmy, pull-up and water climb-outs, or selects the existing third-person view. Schema 46; see [note 229](documentation/229-d35g-first-person-mantles.md) for verification and coverage limits.

**Desired result:** Implement an eye path over the lip with hang/shimmy/pull-up hands and comfortable orientation; retain native motion/events for ground/object/airborne/water entry and abort/drop.

**Perspective/configuration:** MANTLE VIEW: First-Person / Legacy Third-Person, including water climb-out. Ladder/pole exit ownership follows the shared transfer classification.

**Source references:** recomp/src/ttk/first_person.inc:first_person_update swim_exit; modern_controls.cpp:mantle_state_early; ledge_reach.inc; swim.inc; pc_input.cpp:ledge drop/restore; documentation/214-d08t8-alley-platform-hang.md.

**Reproduction and tests:** Private sewer and alley platform, crate/furniture and level-geometry ledges; hold-E airborne catch, shimmy, pull-up, Space/drop, blocked pull-up, water exit and save in hang; both view choices.

**Acceptance:** Continuous FP through lip crossing without ceiling/ledge penetration or invalid hands; interrupted moves restore current selected view; input, root/collision and weapon stow/redraw match baseline; water-to-land never briefly uses orbit in FP.

**Regression risks:** Large root/posture changes, head inside lip, stale previous water mode, shared ladder/pole exits, near-wall clipping and visual nausea.

### D35G1 - Slot-5 jump edge/corner screen artifact

**Status:** Done, user-accepted 2026-10-25. User accepted.
Implementation, tests, backlog research and documentation closeout authorized.
Explicitly selected for immediate work, 2026-10-25.
Report: after loading current slot 5, jumping into roughly the ledge edge/corner,
rather than cleanly landing on top or holding E to mantle, puts an artifact on
screen. Reference: local `research/screencaps/jump-artifact.mp4` (37.9 seconds).
The video shows a brief broad skin-colored polygon across the first-person view
on several edge contacts, alongside separate deliberate mantle sequences.
Use a fresh private slot-5 copy; distinguish body/arm geometry, clipping, camera
and replay causes before changing code. Acceptance: repeated edge/corner jumps
without the artifact at 60/high refresh; preserve ordinary landings, E catches,
first-person mantle hands, weapon presentation, global/action Third Person and
Vanilla. The gadget jobs remain Todo. User acceptance and closeout are recorded above.

**Candidate (2026-10-25):** Reproduced native armed step-up 134. Its hidden
viewmodel arms were incorrectly admitted by the mantle near-cull bridge. Clear
the interaction-arm flag when hiding those limbs. Regression fails before and
passes after; player build and four native suites pass. Repeated 60/120 routes
remove the skin-colored artifact; E-stowed native hands remain visible.
[Evidence and limits](documentation/242-d35g1-jump-edge-artifact.md).
User accepted the candidate and authorized closeout; no gameplay/settings change
to either gadget.

### D35H - First-person overhead and monkey-bar traversal

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D35A, D35G, D08J4.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** D35G already supplies first-person eye/hands for ceiling hangs. The accepted D35H implementation separates OVERHEAD VIEW from MANTLE VIEW by ceiling-object ownership, retaining existing presentation and movement. [Note 230](documentation/230-d35h-overhead-perspective.md).

**Desired result:** Implement below-ceiling eye and reachable hand presentation through catch, turn, advance, transfer and drop, without converting body turns into camera roll/sway.

**Perspective/configuration:** OVERHEAD VIEW: First-Person / Legacy Third-Person.

**Source references:** recomp/src/ttk/ceiling_hang.inc:ceiling_hang_state/ceiling_hang_update; modern_controls.cpp:mantle_state_early; pc_input.cpp:ceiling_hang_ready bridge.

**Reproduction and tests:** User reports working monkey bars from current slot 9; its copied save loads at the moat walkway and the route remains unverified here. Private historical overhead slot-3 grate fixture verified; diagonal travel, turn-in-place, mid-span hold, low ceiling, edge/drop and regrab; compare body trajectory under both settings.

**Acceptance:** FP eye clears ceiling and arms; no feedback loop between camera-relative movement and body heading; no mid-span accidental drop; legacy/Vanilla movement and handoffs preserved.

**Regression risks:** Mode-7 overlap with ledge shimmy, camera/body feedback, ceiling clipping and excessive animation sway.

### D35I - First-person climbing walls

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D35A, D35E.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Current behavior:** Mode-3 climb predicate covers wall animations 198..205, but historical free-camera testing did not include a climbing-wall route.

**Desired result:** Verify the user-provided current UI slot-10 wall and transfer states; add panel-clear first-person climbing presentation. User selection 2026-10-25 also authorizes fluid Modernized WASD and diagonal wall climbing, retaining native attachment, boundary/transfer checks and Vanilla behavior.

**Perspective/configuration:** WALL CLIMB VIEW: First-Person / Legacy Third-Person.

**Source references:** recomp/src/ttk/modern_controls.cpp:climb_state_early; ladder_top.inc:pole_sidestep_ready comments; documentation/124-d08j3-climb-camera.md.

**Reproduction and tests:** Locate native climbable-wall object and record flags/overlay; test vertical/lateral movement, top/bottom/side boundary, transfer/drop, armed approach and saved attachment.

**Acceptance:** Actual wall route documented before implementation; continuous safe FP for supported lifecycle, independent mouse look and coherent hands; fluid Modernized WASD with normalized diagonals and prompt stop/reversal; retain native wall boundaries, transfers and exits, with ladder/pole and Vanilla behavior unchanged.

**Regression risks:** Unverified object mapping, side edges, assumed ladder equivalence and broad animation ranges.

### D35I1 - Climb down from a climbing-wall top (slot 7)

**Status: Done (user-accepted; closeout authorized 2026-10-28).** Selected 2026-10-28. User reports no climb-down
prompt while standing above the climbing wall reached in current UI slot 7.
Investigate the actual saved location and native attachment/entry rules using
private copies; provide a bounded Modernized climb-down entry and prompt.
Preserve existing wall movement, exits, ladders, poles, camera policy and Vanilla.
Acceptance: reproduce the missing prompt, verify deliberate entry and downward
travel plus cancellation/reload and unrelated-edge rejection; run relevant
native regressions and obtain user gameplay acceptance. The report that this
may be the only such location remains unverified.

Work log: private slot-7 reproduction confirmed the missing wall-family entry.
Accepted implementation adds E prompt and native 155-to-198 wall attachment, preserving lateral
position. Player build, controls/input/aim/near suites and private 60/120-setting
descent/reload/release probes pass. Existing local camera/settings changes retained.
Evidence and limitations: [note 313](documentation/313-d35i1-wall-top-descent.md).
User accepted. Implementation, documentation, commit and push
closeout authorized. No next job selected.

### D35J - Damage and native inventory transient perspective gaps

**Status:** Done. **Dependencies:** D35.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The bounded research result is accepted; enemy-hit variants, knockdown, heavy-fall and water-hazard behavior remain unverified, with no speculative damage fixes or broader acceptance.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**User-supplied reproduction leads (2026-10-25):** Idle animations may leave
first person: load any state and stand still. Current player UI slot 10:
interact with an NPC. Slot 11: Miner 69er using a lever. Slot 8: use a key.
Slot 9: use a crystal. These are investigation leads, not independently
reproduced causes. Use private copies of these current saves. Include idle
animation coverage in the transient-view investigation; trace the interaction
cases before assigning ownership. Lever/key/crystal use may belong to D35M,
and NPC/scripted camera ownership may belong to D35K. Do not silently expand
D35J into implementation of those jobs or presume a shared cause.

**Research evidence (2026-10-25):** [Note 233](documentation/233-d35j-transient-perspective-research.md). All five supplied cases reproduced on private copies; held native inventory also reproduced. Idle 64/65/66, NPC 277, key/crystal 266 and lever 118 fail the supported-pose gate; native held inventory fails the separate 0x200 guard. Normal camera ownership and the selected first-person preference survive, and each observed case recovers. One survivable RPG blast retained first person; enemy-hit variants, knockdown, heavy-fall and water-hazard coverage remain unverified. The investigation itself made no gameplay changes. D35J1-J3 and D35M subsequently implemented the reproduced gaps.

**Current behavior:** state rejects unknown lower poses/mode histories and +0x224 bit 0x200 outside documented water exceptions. Event-specific hit reactions are not comprehensively mapped.

**Desired result:** Research exact damage/stagger/knockdown/hazard and held-inventory transitions with traces. Produce narrowly scoped fixes only for reproduced gaps; do not pre-authorize broad guard relaxation.

**Perspective/configuration:** Propose DAMAGE REACTION VIEW only if meaningful committed reactions need a choice. Ordinary inventory/pause should preserve view without a redundant toggle.

**Source references:** recomp/src/ttk/modern_controls.cpp:state/hold_button_sampled; pc_input.cpp:Circle tapping; first_person.inc:first_person_update; documentation/222-d35-first-person-audit.md sections 1-2.

**Reproduction and tests:** Private natural enemy hit, explosive knockback, heavy fall, water hazard and held holster/inventory interaction; capture lower/upper anim, flags, modes and owner before/during/after. Separate death from survivable damage.

**Acceptance:** Research maps every reproduced event to reason and ownership with baseline evidence; identifies retained input restrictions and recovery; creates focused implementation child jobs only where necessary. No guessed damage animation IDs or unproven fixes.

**Regression risks:** Granting input during committed hurt, suppressing damage/death logic, confusing equipment flag with script bit, overselling no-repro cases.

### D35J1 - First-person idle fidgets without perspective drops

**Implementation evidence (2026-10-25, before acceptance):** [Note 234](documentation/234-d35j-use-and-idle-first-person.md). First-person idle and held inventory retained; verified NPC, lever, key/door and crystal actions use the shared USE INTERACTION VIEW choice. Player build, four native suites and 99 profile tests pass. Private routes at 60/120, live setting, global third person, pause/load and a Vanilla action-load check pass. User subsequently accepted the delivered result and authorized closeout. Broader variant coverage is not claimed.

**Status:** Done. **Dependencies:** D35J.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The delivered implementation is accepted. Scope and test limits remain recorded in [note 234](documentation/234-d35j-use-and-idle-first-person.md) and [note 235](documentation/235-d35n-mirror-interaction-and-opacity.md).
**Evidence:** [Note 233](documentation/233-d35j-transient-perspective-research.md).

Keep selected first person through native idle fidgets without widening the
movement lease for unrelated states. Slot 10, holster, Caps Lock run mode,
then stand still reproduces lower poses 64/65/66; 67-69 are source-backed
selector candidates requiring coverage. Native idle selection, animation and
movement cancellation must remain intact. Acceptance: comfortable eye/body
presentation across verified variants, normal movement/weapon recovery,
first/third-person and Vanilla regressions, including high-refresh replay.
Investigate stationary Walk-bit timer reset separately before changing input.

### D35J2 - Preserve first person through held native inventory

**Implementation evidence (2026-10-25, before acceptance):** [Note 234](documentation/234-d35j-use-and-idle-first-person.md). First-person idle and held inventory retained; verified NPC, lever, key/door and crystal actions use the shared USE INTERACTION VIEW choice. Player build, four native suites and 99 profile tests pass. Private routes at 60/120, live setting, global third person, pause/load and a Vanilla action-load check pass. User subsequently accepted the delivered result and authorized closeout. Broader variant coverage is not claimed.

**Status:** Done. **Dependencies:** D35J.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The delivered implementation is accepted. Scope and test limits remain recorded in [note 234](documentation/234-d35j-use-and-idle-first-person.md) and [note 235](documentation/235-d35n-mirror-interaction-and-opacity.md).
**Evidence:** [Note 233](documentation/233-d35j-transient-perspective-research.md).

Slot 10, hold Scroll Lock, then release: native +0x224 bit 0x200 drops the eye
view while normal ownership and lower idle 63 remain. Keep presentation in
the selected view without giving movement, fire or interaction permission
through the inventory lock. Acceptance: native selection UI and hold/release
semantics remain usable; taps still holster/draw; input recovers correctly;
no redundant view toggle; verify pause/load, third person and Vanilla.

### D35J3 - First-person NPC interaction presentation

**Implementation evidence (2026-10-25, before acceptance):** [Note 234](documentation/234-d35j-use-and-idle-first-person.md). First-person idle and held inventory retained; verified NPC, lever, key/door and crystal actions use the shared USE INTERACTION VIEW choice. Player build, four native suites and 99 profile tests pass. Private routes at 60/120, live setting, global third person, pause/load and a Vanilla action-load check pass. User subsequently accepted the delivered result and authorized closeout. Broader variant coverage is not claimed.

**Status:** Done. **Dependencies:** D35J.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The delivered implementation is accepted. Scope and test limits remain recorded in [note 234](documentation/234-d35j-use-and-idle-first-person.md) and [note 235](documentation/235-d35n-mirror-interaction-and-opacity.md).
**Evidence:** [Note 233](documentation/233-d35j-transient-perspective-research.md).

Slot 10 E reproduces native lower/upper 277, action bit 0x40 and ordinary
camera ownership. Provide physically appropriate eye/hand presentation for
this committed interaction without changing its callbacks, quotes, timing,
alignment or weapon return. Acceptance: armed/holstered entry, repeated use,
view recovery, first/third-person and Vanilla checks; retain native action
restrictions and verify the desired action-view policy before exposing a row.
Other NPC variants require explicit evidence rather than numeric-range leases.

### D35J4 - Slot-9 time crystal forces third person (bug 5)

**Status:** Done. **Dependencies:** D35J, D35J1-J3, D35M (Done).
**Selected (2026-10-25):** The user selected D35J4 to start immediately.
Only D35J4 is selected; the other four reports remain backlog.

**Accepted and closed (2026-10-25):** User accepted.

**Evidence:** [Note 236](documentation/236-d35j4-time-crystal-perspective.md).
Slot-9 crystal take/return poses 268/267 now use the existing first-person
interaction policy. Build and four native suites pass; private 60/120 routes,
third-person choices, pause/load and Vanilla action-load checks pass within
the recorded limits. The delivered candidate is user-accepted; broader crystal
and campaign coverage is not implied.

**Report:** The time crystal in current slot 9 puts Duke into third person.
The user requests the same first-person treatment as the accepted D35J/J1-J3
work. This is a new reported gap despite earlier bounded crystal-use coverage;
retain that historical evidence without claiming this case is already fixed.

**Acceptance:** Reproduce the reported time-crystal action on a private slot-9
copy, identify its lifecycle, and preserve first person under the applicable
USE INTERACTION VIEW policy. Retain the deliberate Third Person choice,
native crystal events/progression, action restrictions and view recovery.
Verify entry, completion, weapon return and prior idle/inventory/use cases.
Reference: [note 233](documentation/233-d35j-transient-perspective-research.md)
and [note 234](documentation/234-d35j-use-and-idle-first-person.md).

### D35J5 - First-person frozen effect with blue vision

**Status: Done (user-accepted 2026-10-26). Dependencies: D35J, D36G (Done).** User reports freezing returns
the view to third person. Requested result: remain first person with blue vision,
using Duke 3D as the desired visual reference. Verify the real frozen-state flags,
animations and thaw/death transitions before changing presentation eligibility.
Acceptance: blue frozen vision across the full viewport, no unwanted third-person
cut, clean restoration on thaw/death/continue/load and view changes; native frozen
movement/fire restrictions, duration, damage and shattering remain authoritative.
Preserve explicit third-person choice, Vanilla, HUD readability, water/gas/night
vision effects and replay at 60/120. Slot-11 reproduction and candidate evidence:
[note 275](documentation/275-d35j5-frozen-first-person.md). Natural death/continue
and water/gas coverage remain open.

### D35K - Native scripted and special-camera event inventory

**Status:** Done (bounded research accepted with D35 closeout, 2026-10-25). **Dependencies:** D35.

**Selected scope (2026-10-25):** User supplied current UI slot 5, where opening a door returns Duke to third person, and authorized investigation and a fix. Investigate this event within D35K, reuse accepted use-action policy where supported, and record broader event inventory limits. D35 review does not prevent this bounded investigation.
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Accepted follow-up (2026-10-25):** User accepted. The slot-5 perspective fix and visible right-leg kick are Done as D35K1. The broader scripted-event inventory remains Todo; no next job is started.

**Slot-5 result (2026-10-25):** Reproduced native hinged-door pose 116 with normal camera ownership. Added it to the existing USE INTERACTION VIEW presentation-only policy; no script override. Player build, four native suites, private 60/120 routes, view-choice comparisons, pause/load and Vanilla action-load completion pass. User accepted the delivered result. [Note 237](documentation/237-d35k-slot5-door.md).

**Current behavior:** Alternate camera dispatch and native entry/exit are confirmed; indirect overlay callback-to-event mapping remains incomplete.

**Desired result:** Research per-level gameplay special views versus intentional cinematics/frontend; enumerate owner/pivot/inhibit writes, callbacks and return paths. Feed D22 coverage and create bounded per-mechanism jobs.

**Perspective/configuration:** Only propose SCRIPTED GAMEPLAY VIEW for verified controllable events; do not add a blanket cutscene override. Door/mirror choices remain in D35M/N.

**Source references:** Generated resident addresses 0x80025e88..0x80025ee8, 0x8003b36c/0x8003b474/0x8003b4f4, original callbacks/overlays; modern_controls.cpp:state/hook_body; documentation/222-d35-first-person-audit.md native evidence.

**Reproduction and tests:** Use private route captures for level openings, interaction camera objects, boss/event views, potential turret use and endings; trace writes to camera owner/pivot, player camera pointer and script bit; cross-check event names against gameplay.

**Acceptance:** Catalog confirmed entry/exit addresses, callers, exact triggers and intended player control; distinguish cinematic exemptions from missing playable FP; every unresolved mapping remains named; no unsafe global script-bit override.

**Regression risks:** Indirect overlays, transient object lifetime, two-player cameras, bypassed normal hook, misclassifying a cinematic as player camera.

**Accepted research batch (2026-10-25):** [Note 238](documentation/238-d35k-interaction-inventory.md) confirms toilet pose 275 fallback at 60/120, inventories all shared selector classes, and resolves nine alternate-camera trigger subtypes in LEVEL00/05/09. Exact event naming and remaining natural routes are explicit coverage limits. D35K2 is now Done. Further work is driven by user reports in focused D35 child jobs; no exhaustive campaign pass is pending as a condition of this accepted closeout.

### D35K1 - Slot-5 hinged-door first person and visible right-leg kick

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D35M.

**Scope:** Bounded follow-up identified during selected D35K investigation.
Pose 116 retains first person under USE INTERACTION VIEW and visibly kicks
the door with Duke's right leg. Existing kick meshes/poses are reused with
native channel timing; no added damage, sound or door callback changes.

**Acceptance:** User confirms the perspective fix works and explicitly closes
out the right-leg polish. Build, four native
suites, 60/120 routes, Third Person comparisons, pause/load and Vanilla
saved-action completion pass. [Note 237](documentation/237-d35k-slot5-door.md)
retains evidence and limits. Broader D35K event mapping is not completed.

### D35K2 - Toilet first-person use presentation

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D35M, D35K.

Current UI slot 5's type-80 toilet uses committed native pose 275 and falls
back to third person with ordinary camera ownership, then recovers. Reproduced
at 60/120; [note 238](documentation/238-d35k-interaction-inventory.md).

**Accepted:** User accepted. [Note 239](documentation/239-d35k2-toilet-first-person.md). Pose 275 retains first person under USE INTERACTION VIEW; user accepts the delivered framing/comfort. Explicit closeout includes implementation and documentation commit/push.

**Scope:** Add bounded presentation support under USE INTERACTION VIEW. Preserve native action lock, event timing, one-time toilet
effect and weapon stow/redraw. Do not widen locomotion/fire permissions or
script/ownership guards. Type 179 shares metadata class 8 but is unverified.

**Acceptance:** Natural toilet use retains first person when selected; action
and global Third Person choices work; native callback/effect and completion
remain intact; pause/load, 60/120 and successful Vanilla activation comparisons
are verified. Use only private copies. User playtest required.

### D35K3 - Statue interaction drops first person

**Status:** Done (user-accepted 2026-10-25). **Dependencies:** D35K, D35M, D35K2.

**User report (2026-10-25):** in slot 5, interacting with the statue goes
into third person (filed as a new background job). Current UI slot 5 is the
reproduction reference. Do not assume it is the earlier slot-5 door or toilet
checkpoint. Statue identity, level, pose, trigger route and camera ownership
remain unverified; this is a user report, not an agent reproduction.

**Scope:** Investigate the statue interaction as a focused D35 follow-up.
Use a private copy of the current save and ordinary interaction input. Trace
lower/upper pose, mode/history, action flags, owner/pivots/back-pointer and
script bit through entry and recovery. Reuse the accepted interaction policy
if supported by evidence; preserve native alignment, timing, effects, callbacks,
weapon restoration and action restrictions. No blanket pose-range or script
bit override. D35/D35K stay Done; no wider audit is reopened.

**References:** [D35 follow-up method](documentation/222-d35-first-person-audit.md),
[interaction selector and camera inventory](documentation/238-d35k-interaction-inventory.md),
[accepted toilet pattern](documentation/239-d35k2-toilet-first-person.md).
Do not identify this statue with an unmapped selector class without tracing it.

**Acceptance:** Naturally reproduced statue use preserves the selected first
person under the appropriate existing action choice; action/global Third Person
and Vanilla retain their intended behavior. Verify action completion/effects,
recovery, pause/load, 60/120 and adjacent accepted interactions using private
copies. Record limits and obtain user playtest acceptance.

**Accepted:** Current slot 5 is LEVEL09 type-926 statue, native pose 279.
The bounded USE INTERACTION VIEW fix and validation are recorded in
[note 240](documentation/240-d35k3-statue-first-person.md). User accepted.
D35K3, D35 and D35K are Done.

### D35L - First-person death and respawn presentation research

**Status:** Done (user-accepted 2026-10-25; no action needed). **Dependencies:** D35 (research prerequisite waived by the user's no-change decision).
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Accepted behavior:** Actor death flags revoke the modern view and the original third-person death presentation runs. Continue/restart/load reset host state and reacquire the selected view when eligible.

**User decision (2026-10-25):** the user likes that this one goes into third person and has no issue with how it works; explicitly requested closing D35L with no action needed. Preserve the existing death and respawn presentation. The proposed first-person death research, DEATH VIEW option and implementation follow-ups are no longer requested.

**Evidence and limits:** Closed on the user's acceptance of existing behavior, not a new agent test of every death variant or recovery route. No gameplay changes, build or launch required. D35 remains Needs review and D35K remains Todo; this decision closes D35L only.

### D35M - First-person door opening and related use interactions

**Implementation evidence (2026-10-25, before acceptance):** [Note 234](documentation/234-d35j-use-and-idle-first-person.md). First-person idle and held inventory retained; verified NPC, lever, key/door and crystal actions use the shared USE INTERACTION VIEW choice. Player build, four native suites and 99 profile tests pass. Private routes at 60/120, live setting, global third person, pause/load and a Vanilla action-load check pass. User subsequently accepted the delivered result and authorized closeout. Broader variant coverage is not claimed.

**Status:** Done. **Dependencies:** D35A.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The delivered implementation is accepted. Scope and test limits remain recorded in [note 234](documentation/234-d35j-use-and-idle-first-person.md) and [note 235](documentation/235-d35n-mirror-interaction-and-opacity.md).
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**D35J baseline evidence (2026-10-25):** [Note 233](documentation/233-d35j-transient-perspective-research.md) reproduces current slot 8 key/door use and slot 9 crystal use (lower 266), plus slot 11 Miner 69er lever use (lower 118). Item upper pose 47 retains first person; the full-body action drops it. All retain normal camera ownership and recover. The implemented presentation-only use path covers these verified selectors.

**Current behavior:** User confirms door opening switches to third person (2026-10-24). E stow/action/redraw and native finder/callback routing are known; the exact door animation, script flag or owner causing this report is not yet traced.

**Desired result:** Reproduce door opening, then provide an aligned, comfortable eye/hand interaction through completion and weapon return. Survey switches/key locks/mission-item insertion for the same mechanism; split materially different systems into children.

**Perspective/configuration:** DOOR VIEW: First-Person / Legacy Third-Person. Share a broader USE INTERACTION VIEW only if research proves the same lifecycle; do not conflate with push/mantle or mirror preference.

**Source references:** recomp/src/ttk/pc_input.cpp:update interaction_pending/restore_owned and input_pad; modern_controls.cpp:interaction_ready/interaction_alive/interaction_restore_ready/state; apartment_interaction.inc:apartment_switch_query; shortcuts.inc:mission_use; native 0x80051890 -> 0x80077f28 and object callback table 0x800dd84c.

**Reproduction and tests:** Locate a user-reported ordinary opening door using private save copy; record E entry, lower/upper animation+track, owner/pivot and flags. Compare armed/holstered, locked/unlocked, repeat press, obstruction, key use, moving door and exit. Test switches separately before grouping.

**Acceptance:** Exact reproduced cause recorded before gameplay edits; FP option retains a physically correct eye and action animation/events; legacy returns to current selected view; no early item use, duplicate callback, collision bypass or lost weapon redraw. Suspected switch/key cases are not claimed fixed without tests.

**Regression risks:** Door callback scripts, alignment root motion, event timing, closed-door transparency, animation-only fix missing alternate camera ownership; old security-card freeze cause remains unresolved.

### D35N - First-person mirror interactions

**Status:** Done. **Dependencies:** D35A.

**Accepted and closed (2026-10-25):** User accepted and requested the closeout after delivery of the combined idle, inventory, use and mirror candidate. The delivered implementation is accepted. Scope and test limits remain recorded in [note 234](documentation/234-d35j-use-and-idle-first-person.md) and [note 235](documentation/235-d35n-mirror-interaction-and-opacity.md).
**Research:** [D35 central audit](documentation/222-d35-first-person-audit.md).

**Scope added by user (2026-10-25):** Current UI slot 12 reproduces the mirror interaction. Current slot 7 reproduces unwanted translucency when Duke approaches a mirror. Both are explicitly part of the ongoing D35J/M candidate work. Keep reflected Duke opaque at close range while preserving intentional power-up effects and Vanilla. The user reported the previous idle/use fixes solid so far, then accepted the combined result and requested closeout.

**Implementation evidence (2026-10-25, before acceptance):** [Note 235](documentation/235-d35n-mirror-interaction-and-opacity.md). Slot 12 uses pose 278 with normal camera ownership; the eligibility fallback caused the perspective switch. The candidate keeps this action in first person with an independent MIRROR VIEW preference. Slot 7 reflected Duke now bypasses only native proximity fading, retaining intentional effects and Vanilla. Build/native/profile tests and private 60/120 interaction/reflection routes pass; the user subsequently accepted the delivered framing. Broader mirror coverage is not claimed.

**Desired result:** Reproduce the mirror interaction and identify whether it is an animation-owned interaction or native special view. Implement appropriate first-person eye/hands/interaction timing while retaining full reflected Duke and optional legacy presentation.

**Perspective/configuration:** MIRROR VIEW: First-Person / Legacy Third-Person, independent of door preference unless user later chooses consolidation.

**Source references:** recomp/src/ttk/pc_input.cpp:E interaction lifecycle; modern_controls.cpp:normal-camera hook and actor draw 0x800348d8 (primary 0x8003769c, mirror 0x8003816c); first_person.inc:first_person_draw/weapon_draw_bounds; native callback and 0x8003b36c special view are tracing candidates, not proven mirror cause.

**Reproduction and tests:** Locate an interactive mirror with private setup; distinguish passive looking/reflection from E-triggered action; trace object type/callback, lower/upper animations, flags and both camera owners; test repeated/aborted interaction, weapon redraw, first/third global views and reflected head/arms/jet flames.

**Acceptance:** Report exact cause before implementation; complete interaction remains first person with correct timing and readable reflection; primary-view hiding never hides reflected Duke; legacy restores current preference; no duplicated event/quote or ownership leak.

**Regression risks:** Confusing mirrored drawing with perspective ownership, head flags leaking to reflection, scripted transform and animation timing; do not infer cause solely from special-camera routine proximity.

### D35N1 - Missing mirror voice line at slot 6 (bug 3)

**Status:** Done (user-accepted 2026-10-30; closeout authorized; with D35N2; [note 329](documentation/329-d35n1-n2-mirror-reach.md)). **Dependencies:** D35N (Done).

**Cause and fix:** the mirror and its line (pose 278, random line 50-52) are
native and intact. The mirror stands behind a counter, so the 512-unit E use
finder ray never reaches it (732 units) and E does nothing. In Modernized the
finder's first ray is aimed through a mirror's center (interaction class 11/15
with the use flag) up to 896 units within a 35-degree view cone, in Duke's
room only. The original callback, line-up, pose, line choice and repeat rules
are unchanged; Vanilla is unchanged.

**Report:** Duke does not say the mirror voice line at current slot 6. The
user identifies this as an original-game level-design oversight, rather than
a recomp regression; that attribution has not been independently verified.

**Acceptance:** Identify the intended mirror interaction and missing quote
trigger, then restore the appropriate line in Modernized with correct timing
and repeat behavior. Preserve mirror perspective/reflection behavior and
other quotes. Keep the original Vanilla behavior.

### D35N2 - Missing mirror voice line at new slot 8

**Status:** Done (user-accepted 2026-10-30; closeout authorized; reported 2026-10-29; fixed with D35N1, [note 329](documentation/329-d35n1-n2-mirror-reach.md)). **Dependencies:** D35N (Done); do with D35N1.

**Cause and fix:** as D35N1. The user's recollection was right: the dresser
keeps Duke 541 units from the type-750 mirror, beyond the 512-unit ray. Fixed by
the same mirror-only reach.

**Report:** In the Old West (user's new UI slot 8, 22:33), pressing E at a
mirror does not make Duke say his usual mirror line. The user recalls a
similar case where a table or other object was in the way of the mirror.
Private copy: `recomp/analysis/d17am3/playtest-fixture`.

**Acceptance:** As D35N1: find the interaction and quote trigger, restore the
line in Modernized with correct timing and repeats, keep Vanilla.

### D36 - First-person body, arms and interaction presentation quality audit

**Status: Done (research accepted 2026-10-26).** User accepted the research
and requested the closeout. D36A-F and the roadmap in
[note 257](documentation/257-d36-first-person-presentation-audit.md) are accepted
as the reference for subsequent first-person presentation work. Source findings,
private observations, hypotheses and coverage gaps retain their evidence labels.
Acceptance does not establish every reported cause or authorize implementation. D35 and its accepted children remain
Done; this is presentation refinement, not a reversal of their accepted behavior.

**Mission:** establish a cohesive, visually convincing, professional first-person
experience across the entire game while retaining the original PlayStation style.
Preserve successful first-person gameplay and interaction work. Research existing
systems, identify actual causes, evaluate the smallest coherent architecture, and
present independently implementable follow-ups for review before fixing anything.
The player should not need to excuse floating hands, detached limbs, popping or
inappropriate poses as implementation limitations.

**Dependencies:** accepted D11/D12 and D35 presentation work, D08K animation work,
and D08A26 custom first-person equipment. These are reference baselines to inspect,
not jobs to reopen. D37 is separate; D36 must cross-reference its eventual findings
without assuming a common cause or waiting to begin independent visual research.

**Research task breakdown:** D36A-F below are accepted research deliverables,
not authorized implementation jobs. D36A establishes the inventory; D36B-E investigate domains;
D36F consolidates evidence and proposes the implementation roadmap. Future coding,
asset and animation jobs must follow the evidence, receive stable IDs and explicit
selection, and must not be silently started as part of this audit.

### D36A - Existing first-person systems and state catalog

**Status: Done (research accepted 2026-10-26). Catalog in [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on accepted D11, D12, D35, D08K and D08A26 work.**

Read relevant repository instructions, source and prior engineering notes before
proposing changes. Catalog camera/viewmodel rendering; weapons, hands and arms;
body visibility and suppression; legs and locomotion; quick kick; ladders, chains,
poles, walls, overhead traversal and mantles; swimming/underwater movement and
jetpacking; push/pull; keycard, crystal, vending-machine, wheel and other object
interactions; scripted activities, death/respawn and other transitions. Include
first-/third-person user preferences and accepted fallback mechanisms.

Trace model hierarchy, transforms and attachments, animation selection, geometry
visibility, culling, clipping, projection/depth and lighting. Search the whole
codebase for every first-person override/workaround and state transition, including
activities not listed in the user's examples. Establish which behavior is accepted,
intentional, incomplete or suspect; do not duplicate existing systems or undo prior
work. Identify shared ownership and pose/visibility restoration paths.

**Acceptance:** a source- and documentation-linked state catalog covers all
identified activities, entry/active/exit paths and overrides, with function names,
verified animation identifiers and relevant model parts where available. Explicitly
list coverage gaps instead of claiming comprehensive observation without evidence.

### D36B - Weapon arms and hands: complete geometry audit

**Status: Done (research accepted 2026-10-26), [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on D36A.**

Reproduction reference: load the new Time to Kill level and use the existing
`dnstuff` cheat. Verify the actual level and weapon identities during research;
The level name follows the user's description, not a confirmed level ID.
Inspect every weapon, alternate weapon sharing an inventory slot, and upgraded
variant. Do not limit coverage to these reported examples:

| Inventory slot | User observation | Research question |
| --- | --- | --- |
| 1 | Throwing axe and knife show hands/weapons but no forearms/arms | Missing source geometry, suppression, transforms, clipping or another cause? |
| 4 | Gatling gun looks good but its hand lacks a connected arm | How should hand, arm and weapon join in the existing pose? |
| 6 | Grenade-type weapons show hands but no arms | Can shared geometry/attachments serve all variants? |

Distinguish original model composition from our first-person suppression,
attachment/animation transforms, near-plane clipping and renderer limitations.
Evaluate a unified arm solution against weapon-specific geometry, attachments and
poses. Arms must connect plausibly wherever naturally visible, without adding
geometry that obscures the weapon or creates an unnatural pose.

**Acceptance:** a complete weapon/variant matrix records observed visibility,
source evidence, confirmed causes or labeled hypotheses, viable solutions and
trade-offs. Cover idle, fire/throw, switching, crouch, look extremes and relevant
movement/interruption states. Preserve accepted weapon framing and mechanics.

### D36C - Body/legs and quick-kick presentation audit

**Status: Done (research accepted 2026-10-26), [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on D36A.**

Investigate normal walk/run leg visibility while looking down: limbs reportedly
appear/disappear unpredictably. Trace body-part rules, camera-relative clipping,
near-plane intersections, transforms, culling, animation frames and locomotion
transitions. Slot 12 ladder arms generally work; disappearing torso when looking
straight down may be an intentional anti-obstruction choice, not a required fix.
Evaluate retaining that behavior, body placement, mesh adjustments, selective
visibility and restricted downward look. Camera restrictions are permissible only
with justification and comparison to alternatives, not the default remedy.

Preserve the successful Q quick kick and investigate three distinct observations:

- Depth/overlap: with long weapons, especially Gatling, the foot appears closer
  than the barrel. Inspect coordinate systems, projection, depth and animation
  placement. Establish convincing relationships across weapon sizes rather than
  indiscriminately pushing the foot behind every weapon.
- Third leg: normal legs remain visible looking down while an additional kick leg
  animates. Compare replacing/suppressing the corresponding normal leg with other
  rendering approaches; restore normal visibility reliably afterward.
- Mirrored equipment: the kick appears to mirror Duke's right leg, exposing an
  incorrect holster arrangement. Verify the actual mesh/orientation; compare the
  correct original leg, attachment/animation correction, mesh modification and a
  dedicated first-person jeans-and-boot mesh without the holster.

**Acceptance:** each observation has evidence and a recommended approach with
alternatives. Test planning covers short/long weapons and variants, costumes,
standing/crouching, walk/run, look extremes, kick start/impact/end/interruption and
save/load restoration. Quick-kick timing, damage, hit detection and responsiveness
must remain unchanged. No cause is considered confirmed merely from appearance.

### D36D - Interaction arms, poses and attachment audit

**Status: Done (research accepted 2026-10-26), [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on D36A. Slot 8 push/pull is a high-priority example.**

Current user save-slot references (2026-10-26) are reproduction pointers, not proof
of cause; verify actual loaded scene/state and use private copies for research.

| Save slot | Interaction | Reported observation |
| --- | --- | --- |
| 11 | Keycard insertion | Floating hand; partial arm appears/disappears |
| 10 | Vending machine | Arm appears abruptly cut off |
| 9 | Crystal insertion | Only hand holding crystal is visible |
| 8 | Dumpster push/pull | Detached arms move erratically |
| 5 | Wheel turn | Hands lack properly connected arms |
| 12 | Ladder | Arms generally work; downward body visibility needs review |

For every interaction inspect animation, hierarchy, attachments, visibility and
camera behavior. Determine whether existing third-person animation can be adapted
reliably or a dedicated first-person pose/animation is preferable. Expand coverage
to every relevant activity found by D36A: chains/poles, walls, overhead traversal,
mantles, water climb-outs, swimming, flight, scripted uses and object manipulation.
Audit limb/object/camera clipping, inappropriate poses, unexpected geometry,
visibility changes, state-transition instability and pose restoration after use.

Slot 8 requires particular attention to original turning/repositioning/body motion
and whether those transforms explain the reported erratic arms. Evaluate a stable,
plausible first-person pushing/pulling pose or animation. This is a proposed avenue
to investigate, not a confirmed cause or selected implementation. Any future visual
fix must preserve movement, collision and interaction mechanics.

**Acceptance:** a per-interaction evidence matrix covers entry, sustained activity,
exit, interruption, weapon switching, look extremes and saving/loading where valid.
Record intentional suppression separately from defects. Preserve working animations,
perspective preferences and accepted fallbacks; do not hide arms or force third
person merely to avoid doing the presentation work.

### D36E - Geometry, animation and shared-presentation architecture evaluation

**Status: Done (research accepted 2026-10-26), [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on D36A; informed by D36B-D.**

Evaluate the demonstrated Blender custom low-poly asset pipeline, Photon Studio
asset creation/processing workflow, and runtime mesh manipulation. Review D08A26's
first-person gas-mask geometry and environmental lighting as existing capability;
verify reusable integration points rather than assuming assets alone solve poses.
Original Duke geometry is an option, not an exclusive constraint.

Compare reuse of original meshes; dedicated arms; interaction-specific poses;
retargeted/reused animations; attachment corrections; selective mesh visibility;
camera/clipping corrections; small original replacement assets; and shared arm/hand
conventions. A hybrid of weapon-specific combat geometry and interaction poses may
be best, but must follow the evidence. Evaluate a shared body-presentation layer
for consistent ownership, transforms, lighting, visibility and restoration, versus
extending existing systems. Prefer the smallest coherent architecture that meets
the quality target; do not default to rewriting the renderer or animation system.

**Acceptance:** alternatives and trade-offs are grounded in D36A-D evidence, with
reuse opportunities, asset requirements, performance implications, integration
boundaries and serialization risks explicitly identified. Separate architectural
foundation work from asset creation, animation refinement and isolated corrections.

### D36F - Visual standards, traceability and implementation roadmap

**Status: Done (research accepted 2026-10-26), [note 257](documentation/257-d36-first-person-presentation-audit.md). Depends on D36B, D36C, D36D and D36E.**

Use Duke Nukem: Zero Hour Overclocked's first-person presentation as a comparative
quality reference where accessible; cite what was actually reviewed and disclose
unavailable references. Do not assume its implementation or architecture transfers.

Define observable quality standards: anatomically plausible connected limbs,
consistent intentional visibility, stable weapons, convincing interactions, correct
orientation, sensible camera-relative placement, no floating/detached parts or
unexplained extra limbs, no distracting clipping/popping, consistent environmental
lighting and PS1 style, smooth state transitions and responsive gameplay.

Deliver a comprehensive technical audit in the existing numbered documentation
structure. Allocate the next unused document number at research time; intake does
not reserve a number or create an empty report masquerading as findings. Include
state and weapon catalogs, defect root-cause analysis, geometry/animation option
evaluation, source/function/model/animation references and prior documentation.

Build a traceability matrix linking each observed defect to evidence/source,
confirmed cause or hypothesis, proposed solution, future sub-job and test case.
For every proposed implementation job provide:

1. Problem and its visible/technical impact.
2. Evidence: source, model, animation state and save-slot reproduction.
3. Confirmed root cause or clearly labeled hypothesis/remaining investigation.
4. Recommended technical solution.
5. Viable alternatives and their trade-offs.
6. Dependencies and prerequisites.
7. Risks and possible regressions.
8. Observable acceptance criteria.
9. Specific tests: slots, weapons, interactions and state transitions.

Prioritize by visual severity (including slot 8), architectural dependencies,
complexity and regression risk. Consolidate shared causes where justified rather
than prescribing isolated patches. The roadmap must be reviewable before any
implementation starts. Cross-reference the separate D37 report without conflating
movement failure with presentation defects.

**Regression requirements for all proposed work:** preserve save compatibility,
single-player behavior, weapon mechanics/switching, quick-kick damage/timing,
interaction functionality, first-/third-person settings, camera/input response,
rendering/lighting, accepted performance/refresh behavior and Vanilla gameplay.
Explicitly identify changes that could affect serialized player/animation state.
Recommend practical automated or reproducible visibility, animation-restoration
and transition tests, including enter/leave, look up/down, weapon switching and
save/load in relevant states. State limits where automated tests cannot certify
visual quality; require appropriate captures and gameplay review.

**D36 completion:** the full audit, standards, traceability matrix and dependency-
aware roadmap are delivered for user review, with gaps and uncertainty explicit.
Research must leave the accepted single-player build untouched. No gameplay,
renderer architecture, player model, animation asset or save-format modifications;
no silent third-person fallback replacement and no discarded working interaction
animations. Research acceptance is not implementation or commit/push authorization.

### D36H1 - Gatling left-hand underside contact

**Status: Done (user-accepted 2026-10-26). Depends on D36G/D36H (Done).** Make the left hand visibly hold
the bottom of the Gatling at first-person idle. Research finds existing support
geometry using the native wrist relation, without a dedicated underside anchor;
contact placement still needs live measurement. Preserve accepted weapon framing
and connected arms. Acceptance: convincing underside contact for base/Laser
Gatling at idle and across fire/return/switch, stance/look and replay transitions,
with the note 263 ownership, gameplay and Vanilla regressions intact.

### D36H2 - Buffalo Rifle grip-area flicker

**Status: Done (user-accepted 2026-10-26). Depends on D36G/D36H (Done).**
User accepted the left-hand turning fix and right-wrist running follow-up, then
explicitly authorized lock-in and closeout. The left grip has a small rifle-local
seating correction; the right cuff retains its ready alignment during running.
Accepted Buffalo lift/cock/return, weapon/right-hand anchor and native gameplay
remain preserved. [Note 277](documentation/277-d36h2-buffalo-grip.md) records
source diagnosis, measured ordering stability, tests and bounded visual coverage.

### D36H3 - Realistic two-handed weapon/hand motion while running

**Status: Done (user-accepted 2026-10-26). Dependencies: D36G, D36H, D36H1 (Done).** User reports excessive
right-hand movement with shotgun (3), Gatling (4), Energy Weapon (7), Flamethrower
(8) and Freezethrower (0). Make the running motion more restrained and plausible,
with both hands coherently attached. First compare idle/walk/run/strafe and
start/stop, using actual equipment records and upper-channel states. Follow the
D36 audit and preserve accepted framing, D36H1 contact, camera bob, recoil,
reload/fire timing, muzzle/aim, lighting, save/replay and Vanilla. Acceptance:
user-approved natural motion for all five families and upgrades, no hand/weapon
separation or start/stop pops at 60/120, crouch/swim/flight and switching intact.
Display-only running-arm correction implemented; build, native suites and private
60/120 checks pass. Final revision accepted; lock-in and closeout authorized. [Note 271](documentation/271-d36h3-running-arm-motion.md).

### D36H4 - Connected unarmed locomotion arms

**Status: Done (user-accepted 2026-10-26). Dependencies: D36G/H/I/J and D36H3 (Done).**
Selected 2026-10-26: stand up, research, then immediately implement. User reports
floating hands with slot 1 (Boot/unarmed) while running and looking slightly down.
Research the actual equipment state, semantic arm transforms and pre-polygon
culling before choosing the smallest presentation correction. Reuse accepted
limb ownership and native arm geometry. Acceptance: connected visible hands and
arms through idle/walk/run/strafe/start-stop and pitch sweeps; preserve weapon
switching, Q, native motion/events, world occlusion, third person, Vanilla and
60/120 replay/load restoration. User accepted the lowered revision and authorized
implementation, tests and documentation commit/push. Research and bounded
verification evidence: [note 272](documentation/272-d36h4-unarmed-running-arms.md).


**Latest closeout (2026-10-26): D36H3 is Done. User accepted the final running-arm and support-grip presentation and explicitly authorized lock-in/closeout. [Note 271](documentation/271-d36h3-running-arm-motion.md). No next job started.**



**Latest closeout (2026-10-26): D08A30 is Done. User accepted reversed weapon-wheel direction and explicitly authorized lock-in/closeout. Wheel up selects next; wheel down selects previous. No next job started.**

**Latest closeout (2026-10-26): D08A29 is Done. User accepted running weapon selection and explicitly authorized lock-in/closeout. D08A30 (reverse weapon-wheel direction: up = next, down = previous) is Todo only. [Note 270](documentation/270-d08a29-running-weapon-selection.md). No next implementation started.**

**Latest closeout (2026-10-26): D36H1 is Done. User accepted the Gatling underside grip and explicitly authorized lock-in/closeout. D08A29 (wheel weapon changes while running), D36H3 (restrained two-handed running motion) and D35J5 (first-person frozen blue vision) are Todo, with bounded source investigation only. No next implementation started. [Note 268](documentation/268-d36h1-gatling-grip.md), [note 269](documentation/269-running-weapons-and-frozen-view-intake.md).**

**Latest closeout (2026-10-26): D17Z and D17AA are Done. User accepted both fixes and explicitly authorized lock-in and closeout. D19Q3 is also Done by the user's completion correction. Accepted executable `9342a18490c3b9304371f3f2d2d3cabce077f000a13465f326b1392ebfa9eb32`. [Note 266](documentation/266-d17z-medieval-wall-textures.md), [note 267](documentation/267-d17aa-wall-block-ordering.md). No next job started.**

**Earlier backlog intake (2026-10-26): D36H1 Gatling underside grip and D36H2 Buffalo grip-area flicker remain Todo. D17Z was subsequently implemented and accepted; see closeout above. [Note 263](documentation/263-weapon-grips-and-medieval-wall-intake.md). Preserve `research/screencaps/medieval-glitch-wall.mp4` and remind the user to compare it when D17Z is fixed.**

**Latest accepted research (2026-10-26): D36 and D36A-F are Done. [Note 257](documentation/257-d36-first-person-presentation-audit.md) is the accepted first-person presentation audit and roadmap. D36G is Done (user-accepted); D36H is Done (user-accepted); D36I is Done (user-accepted); D36J is Done (user-accepted); D36K is Done (user-accepted); D36L remains unstarted.**

**Latest closeout (2026-10-26): D23D is Done. User could not reproduce the Level 9 slowdown and reports a problem-free playthrough. Closed on user playtest evidence; no build change or new profiling.**

**Latest accepted job (2026-10-26): D23C moat slowdown recheck is Done. User approved closeout; original sustained slowdown no longer reproduced, brief water-entry cadence dip retained as an unresolved observation. No player-build change or next job started. [Note 253](documentation/253-d23c-moat-recheck.md).**

**Latest accepted job (2026-10-26): D23 performance baseline is Done. User accepted the findings and authorized closeout. [Note 252](documentation/252-d23-performance-baseline.md) preserves the measurements and limits. Player build unchanged; D23C is ready for selection, not started.**

**Latest accepted job (2026-10-25): D08Q9 jetpack walk/run and steroid pace is Done. User authorized lock-in and closeout. [Note 251](documentation/251-d08q9-flight-pace.md). No next job started.**

**Latest accepted job (2026-10-25): D08Q8 smooth jetpack surface following is Done. User accepted and authorized lock-in/closeout. [Note 250](documentation/250-d08q8-flight-clearance.md). No next job started.**

**Latest accepted job (2026-10-25): D08A24 automatic/instant Bio Mask is Done. User accepted. Automatic entry/exit, instant use while firing and on/off sound accepted; implementation and documentation closeout authorized. [Note 246](documentation/246-d08a24-auto-bio-mask.md). No next job started.**

**Latest accepted job (2026-10-25): D08A25 night vision on/off sound is Done. User accepted. Implementation and documentation closeout authorized. [Note 245](documentation/245-d08a25-night-vision-sound.md). No next job started.**

**Latest accepted job (2026-10-25): D08A23 instant night vision is Done. User accepted. Implementation and documentation closeout authorized. [Note 244](documentation/244-d08a23-instant-night-vision.md). D08A24 remains Todo; no next job started.**

**Latest accepted job (2026-10-25): D08T9 level-5 dumpster repeat grab is Done. User accepted. Implementation and documentation closeout authorized. [Note 243](documentation/243-d08t9-level5-dumpster.md). No next job started.**

**Latest accepted job (2026-10-25): D35G1 slot-5 jump edge artifact is Done. User authorized lock-in and closeout. D08A23 instant night vision and D08A24 automatic Bio Mask remain Todo with initial research. [Note 242](documentation/242-d35g1-jump-edge-artifact.md). No next job started.**

**Latest accepted job (2026-10-25): D35K4 slot-5 wheel turn is Done. User authorized lock-in and closeout. [Note 241](documentation/241-d35k4-wheel-first-person.md). No next job started.**

**Latest closeout (2026-10-25): D35K2 toilet use, D35K bounded research and overarching D35 are Done by user acceptance. Future first-person drops become focused D35 child jobs; no next job started. D35N1 missing mirror voice remains Todo.**

**Latest accepted job (2026-10-25): D35J4 slot-9 crystal take/return perspective is Done. User accepted. [Note 236](documentation/236-d35j4-time-crystal-perspective.md). Other intake jobs remain Todo.**

**Backlog intake (2026-10-25): Five user reports queued as Todo only. D35J4 (bug 5, slot-9 time crystal) is first for future work; no job is started. D08Q7, D08T9, D35N1 and D08Q8 record bugs 1-4. Implementation awaits a later instruction.**

**Latest accepted job (2026-10-25): D35I first-person walls and fluid diagonal WASD is Done. User accepted. [Note 232](documentation/232-d35i-wall-climbing.md).**

**Latest accepted job (2026-10-25): D35F1 chain visibility is Done. User accepted. [Note 231](documentation/231-d35f1-chain-visibility.md).**

**Latest accepted job (2026-10-24): D35G first-person mantles, ledge hangs and water climb-outs is Done. User accepted. [Note 229](documentation/229-d35g-first-person-mantles.md).**

**Latest accepted job (2026-10-24): D35F first-person chains/poles is Done. User accepted. [Note 228](documentation/228-d35f-first-person-poles.md).**

**Latest accepted job (2026-10-24): D35E first-person ladder lifecycle is Done. User accepted. [Note 227](documentation/227-d35e-first-person-ladders.md).**

**Latest accepted job (2026-10-24): D35D first-person push/pull/grab is Done. User accepted. [Note 226](documentation/226-d35d-first-person-push-pull.md).**

**Latest accepted job (2026-10-24): D35C jetpack perspective option is Done. User accepted. [Note 225](documentation/225-d35c-jetpack-perspective.md).**

**Latest accepted job (2026-10-24): D35B swimming perspective option is Done. User fully accepted the First Person / Third Person choice and explicitly requested closeout. [Note 224](documentation/224-d35b-swimming-perspective.md).**

**Latest accepted job (2026-10-24): D08Z6 blocked-run ledge jumps and first-press response are Done. User accepted revision 2 and explicitly authorized lock-in/closeout. [Note 218](documentation/218-d08z6-blocked-run-jumps.md).**


**Latest accepted job (2026-10-24): D08AF plunge-to-swimming handoff is Done. User accepted and authorized lock-in/closeout. [Note 217](documentation/217-d08af-plunge-swim-handoff.md). D08Z6 is now Done; see its acceptance entry above.**

**Latest accepted job (2026-10-24): D08T8 apartment alley platform pull-up/drop is Done. User confirms it works exactly as intended and authorizes closeout. [Note 214](documentation/214-d08t8-alley-platform-hang.md).**

**Latest accepted job (2026-10-24): D20G reload-halt investigation is Done (not reproduced; cause unresolved). If a similar save/load GPU halt or corruption recurs, revisit D20G and [note 213](documentation/213-d20g-slot11-load-halt.md) before starting from scratch. D08T8 is now accepted; see note 214.**

**Latest accepted job (2026-10-24): D08T5 alley dumpster ladder limit is Done. Slot 7's X 7292 is the maximum push toward the ladder. [Note 210](documentation/210-d08t5-dumpster-limit.md).**

**Latest accepted job (2026-10-23): D08L1 walking and crouched walk-offs is Done. Executable `8de27e4cae38b5053c5b456c3fc60ef96a2d2a46df4630dbb7309a8c01a63097` is the accepted baseline. [Note 209](documentation/209-d08l1-walk-offs.md).**


**Latest accepted job (2026-10-23): D08T3 Free Push is Done. Executable `1e6c1004a8d32da3758035c3eca3a90de66de3971ade2a5e4c27731738c3c118` is the accepted baseline. New Todo: D08L1, walking/crouch-walking off ledges. [Note 208](documentation/208-d08t3-manual-push-pull.md).**

**Latest accepted job (2026-10-23): D26B view/control ownership is Done. Executable `a7ef7350de0b11fcb8235786e8a790faff19ddcc12dc9c186f6b320b4cc2caec` is the regression baseline. [Note 207](documentation/207-d26b-view-ownership.md).**

**Latest accepted job (2026-10-22): D17S AUTO frame rate is Done. Executable `482a3479813ddca0da3a5237034b2b84edf22c77ede8061f339a64c313eba1e9` is the regression baseline. [Note 203](documentation/203-d17s-auto-frame-rate.md).**

**Latest accepted job (2026-10-22): D12D upgraded first-person weapon framing is Done. Executable `bb86f2da7265785ba692c3dadbbcc19e03e5d5f19e0a02d2cd85a57b28e390d0` is the regression baseline. [Note 199](documentation/199-d12d-upgraded-viewmodels.md).**

**Latest acceptance (2026-10-22): D08K5 final coverage and D08K crouch-walking parent are Done. No gameplay changes; D17R2 executable remains the regression baseline. [Note 198](documentation/198-d08k5-crouch-coverage.md).**

**Latest accepted job (2026-10-22): D17R2 (angle-dependent black sky); executable `c8524d2c08d0b935b92f54780642d9e2e92e9f218ac88823212278d491aa0318` is the regression baseline. [Note 197](documentation/197-d17r2-angle-dependent-black-sky.md).**

This is the canonical job list for our **Duke Nukem: Time to Kill** PC project, targeting the owned US SLUS-00583 disc. The ambition is a polished, game-specific PC edition: faithful original play plus an optional modern experience. This is a plan, not a list of features already available.

Invoke **`$continue-duke-recomp`** (Codex) or **`/continue-duke-recomp`** (Claude Code) to see the current jobs and choose one. You can also request a job directly: **`$continue-duke-recomp work on D01`** or **`/continue-duke-recomp work on D01`**. The skill reads this file rather than keeping a second backlog. It must not automatically start the next job.

**Latest accepted job (2026-10-22): D08K11 (Modern crouch and crouch walking in grounded shallow/mid-depth water); executable `1e16b7eaabeef854bddc5f777cbc2f487b89f839491a9dfca4a78b576039c1f8` is the regression baseline, [note 193](documentation/193-d08k11-shallow-water-crouch.md).** Earlier: **Latest accepted job (2026-10-22): D08K10 (first-person crouched weapons retain standing framing, including high-refresh crouch walking); executable `72edb8aec75b3786e92359e29b654ef6e18911ae27c7edda0ea46049698d623f` is the regression baseline, [note 192](documentation/192-d08k10-crouched-viewmodel.md).** Earlier: **Latest accepted job (2026-10-22): D08K9 (held crouch takes over on soft touchdown; CROUCH owns the feature, LANDING hidden from Advanced). Executable `a77ba035cdbbbfa983e6f02ca1d02aca552f97c1bf07531afa672f0e1d0bef91` is the regression baseline, [note 191](documentation/191-d08k9-crouch-on-landing.md).** Earlier: **Latest accepted job (2026-10-22): D20E (the statistics screen reads ENEMIES KILLED X OF Y, Y by the level load's own enemy rule; accuracy dropped, damage taken parked); executable `156b7e93695588bf65a8e1ed64957a1dbe1686d07adea819665668c2d79f61ef` is the regression baseline, [note 183](documentation/183-d20e-statistics-research.md).** Earlier (2026-10-21): **D20F (the statistics screen's CONTINUE / SAVE GAME are a selectable list under the lines: Up / Down / wheel, Enter chooses, V still saves; the original's wait is about 1 s); executable `3e1b96bc8faab8834e9c9e2ed3ffaceb236ed72de7e4c2fcd7142b1be13be496` is the regression baseline, [note 180](documentation/180-d20f-statistics-list.md).** Earlier (2026-10-21): **D20B (the one-player statistics screen is ours in the original look; SAVE opens our SAVE GAME, nothing in Modernized writes a game save to the memory card; LOAD GAME shows LEVEL COMPLETE saves with the level's last picture; console `endlevel` for testing; menu host image follows the presented 4:3 / 16:9 rect); executable `f9687072f1387bb2b343cc291aa0d2bbb6501ad87f5f53fdcdf681d0888d2866` is the regression baseline, [note 179](documentation/179-d20b-statistics-screen.md). New Todo: D20F (selectable CONTINUE / SAVE GAME), D20D (richer statistics), D20E (statistics research).** Earlier (2026-10-21): **D17R (the sky now runs to both edges in widescreen: the shared sky routine's color fill, camera-facing backdrop and clip rectangle are widened by the widescreen margin; 4:3 and Vanilla unchanged); executable `fbab9bc39f40bc820e4acf06dc161b6ada7ae730814ba174cb35f1807606552d` is the regression baseline, [note 172](documentation/172-d17r-sky-edges.md).** Earlier (2026-10-20): **D19Q1 (SAVE GAME's picture read from stale CPU VRAM, the image at the previous save; the grab now syncs the GPU renderer first); executable `92178369fc5153178009edf801bd5c07299fee5d6d9bab927ea6ca2b6fc3e043` is the regression baseline.** Earlier (2026-10-20): **D19Q (SAVE GAME on the pause list, LOAD GAME's page with every slot open, OVERWRITE THIS SAVE? with NO first, SAVED / COULD NOT BE SAVED, gameplay thumbnail, LOAD GAME resumes play; atomic slot writes; menu identity guard no longer covers card-restored settings); executable `15e3d7b2c761613f7f3999d107b0ae251fc333ad5322d85bf377f44daffe999b` is the regression baseline, [note 171](documentation/171-d19q-save-game.md).** Earlier (2026-10-20): **D19R (startup memory card wait runs at host speed: the black gap after the movies went from about 2 s to about 0.35 s, the same guest fields, settings still loaded, Vanilla unchanged; closeout delegated by the user); executable `2fb1bd3cc0e8ee78fd94c41da6c66c39a5fe7d5ff4eddd813e321bc2f2833408`, [note 170](documentation/170-d19r-card-wait.md).** Earlier (2026-10-20): **D19K (LOAD GAME on the title, pause and death menus lists our savestates in the menu style, thumbnail beside, Console steel save time, LOAD THIS GAME?, opens on slot 01; startup memory card check runs unseen in Modernized; new Todo D19Q SAVE GAME, D19R startup card hang); executable `37966f924ec6348e1dfcb4a8ce17c5ad320c8b3535c40c4f8610a542abd2afe9` is the regression baseline, [note 169](documentation/169-d19k-load-game.md).** Earlier (2026-10-20): **D19G1 (in-game FRAME RATE applies at once from any launch rate: a 60 launch starts replay presentation mid-session, 60 stops it and returns to the original presentation; software renderer says NEXT LAUNCH); executable `bbfaf117ca261268335c0c19847663a3c02ac7185d24c77fda9ca81f38eecc29` is the regression baseline, [note 164](documentation/164-d19g1-live-frame-rate.md).** Earlier (2026-10-20): D10D (keyboard turning: Left / Right arrows turn the view and Duke everywhere in Modernized play at Duke 3D rates, smooth at high refresh; arrows no longer reach the original D-pad in gameplay; KEY BINDINGS CAMERA rows, schema 35); executable `02150d53b5bdaf636ce7fb5abfe8b311d7cb61f75e75e347bac2a2e511da2892` is the regression baseline, [note 162](documentation/162-d10d-keyboard-turning.md).** Earlier (2026-10-20): **D10C (Duke 3D look keys: Page Up / Page Down look while held and ease back, Home / End lock the look, a tap recenters; first and third person, smooth at high refresh, KEY BINDINGS CAMERA rows, schema 34); executable `ee9d3adee53e952bce7acb0c9bc36840cf44fe0aba37b3e11a56d96038efaa19` is the regression baseline, [note 161](documentation/161-d10c-look-keys.md). New Todo D10D (arrow keys turn left / right).** Earlier (2026-10-20): **D07F (airborne shots follow the crosshair: jumps and falls use the view aim on the camera-only lease; RPG, shotgun, pistol, manual and assisted jump, first and third person); executable `38076cd85f3e0b686cd04d25e8ad6db2c6c2d213d695c775e0c57b8ce0e120ef` is the regression baseline, [note 160](documentation/160-d07f-airborne-shots.md).** Earlier (2026-10-20): **D19G (in-game KEY BINDINGS: every Modernized action, bound at once and saved, swap on conflict, DEFAULT asks; mouse, display, widescreen, camera, view, shoulder, distance and weapon aim live on CONFIRM, frame rate too unless launched at 60); executable `0d42f4523da0c8ec32abd470a6ccc03f1e84ec7dc5bc905265ea33cd3f3b03da` is the regression baseline, [note 159](documentation/159-d19g-options-stage-2.md). New Todo: D07F (airborne shots ignore the crosshair), D10C (Duke 3D look keys), D19G1 (frame rate live after a 60 launch).** Earlier (2026-10-20): **D33 (Modernized by default; `run.py --vanilla` plays Vanilla for one launch; `--mode` and the in-game PROFILE row removed); executable `fa415f5e183167b3b8a64b54959a9d3333f247a823527c7451553e2445d3dff2` is the regression baseline, [note 158](documentation/158-d33-default-profile.md).** Earlier (2026-10-20): **D08AB (SWIMMING MODERN / ORIGINAL in OPTIONS > MODERNIZED; ORIGINAL restores the pre-D08AA water speeds, forced shallow run included); executable `c7557a215c099cfb6ae10484af3555b869a1c7acb627bd0ab72506d246922508` is the regression baseline, [note 157](documentation/157-d08ab-swimming-option.md).** Earlier (2026-10-19): **D08AA (one walk/run pace on land, in shallow water, on the surface and underwater; Shift decides); executable `5e48b2c7cd4d44c92e59f2c7c7d78cd219c0d2f64af53b97570276cc99ed6366` is the regression baseline, [note 156](documentation/156-d08aa-unified-pace.md). New Todo D08AB (SWIMMING MODERN / ORIGINAL menu option).** Earlier (2026-10-19): **D07E (modern shots and movement keep their lease for one game frame, so slow scenes keep crosshair aim; `original` weapon aiming faces the camera); executable `1b3f3283586656df529f440547327307144d17523fe12382bcd3d8b40f2502f5` is the regression baseline, [note 154](documentation/154-d07e-frame-lease.md).** Earlier (2026-10-19): **D19P (death screen QUIT TO MENU beside QUIT GAME, via the game over screen; identity guard no longer covers the selected item `0x800c3f94`); executable `959bc0d76db2f1af64b666e84a9a57046394cea10ac36305877f3bfc9594fa63` is the regression baseline, [note 153](documentation/153-d19p-quit-to-menu.md).** Earlier (2026-10-19): **D22D (energy weapon locks the enemy under the crosshair and damages it; base and upgraded, first and third person); executable `3442279bb8cdde64dbb8d7239586b7f769d5aa311dfae372d61390d1e374ac98` is the regression baseline, [note 152](documentation/152-d22d-energy-beam.md). New Todo: D07E (stale-lease shots use the original auto-aim), D19P (death screen QUIT TO MENU).** Earlier (2026-10-19): **D17V (modern view bob: Duke 3D-style steady tempo, deeper not faster when running, no sway, even forward glide; accepted on strong too); executable `a1fea19a0a437d9637211d993747a55a8767f8238d1d7773e1ceed6fe9a06193` is the regression baseline, [note 151](documentation/151-d17v-view-bob.md).** Earlier (2026-10-19): **D19J (title main menu, difficulty, two player and character pages re-implemented in the original style, QUIT GAME on the title; saves wait for plugin guest calls); executable `a0246cadbcdb5ee4719dc6e5b08bfa8a0945cf696e47dd22e4a1af27e6873a3d` is the regression baseline, [note 150](documentation/150-d19j-title-menu.md). New Todo D19O (frontend redraw flash-back).** Earlier (2026-10-19): **D19M (QUIT GAME on the pause and death lists closes the program, QUIT GAME? YES / NO); executable `de5a152192ba04979e408a436c5f5541f72c6c36aade7e96d4091c86a7937d43` is the regression baseline, [note 149](documentation/149-d19m-quit-game.md). Title main menu item in D19J.** Earlier (2026-10-19): **D19I (in-game menu text at full brightness: drawn at the pause dispatch, after the paused world's darkening); executable `f99b46632c62d1ce43a674b3a494c8246dc5513c0c1b2651d3692db12a557f9c` is the regression baseline, [note 148](documentation/148-d19i-menu-brightness.md). New Todo: D19M (QUIT GAME closes the program), D19N (one OPTIONS screen, the rest under ADVANCED).** Earlier (2026-10-19): **D19H (Escape opens a list-style pause menu, death screen too, in the original style); executable `681ae485de9d04bbd91949f4811c7d62c65859d486414a51e94371ef5adc1ca2` is the regression baseline, [note 147](documentation/147-d19h-pause-menu.md). New Todo: D19I (dimmed in-game menu text), D19J (main menu re-implemented), D19K (integrated savestate LOAD GAME), D19L (menus during demo loads).** Earlier (2026-10-18): **D08O2B (swim-fire aims at the crosshair on every Duke model; shoulders found by part); executable `93093366872c16d100b05746cfc7d6c7745b0560eadecad459b474d2971bae25` is the regression baseline, [note 146](documentation/146-d08o2b-swim-fire-costumes.md). New Todo D08O4 (brief Ctrl dive drifts forward). Queued: D08O4, D19G, D19F, D08AA, D24D, D26G.** Earlier (2026-10-18): **D08G5 (partial cheat entry keeps mouse look; a breaking key acts at once); executable `18597e61f8fe332da32aff5154465d533dd852e6baefde24017766b109f23b79` is the regression baseline. Queued: D19G, D19F, D08O2B, D08AA, D24D, D26G.** Earlier (2026-10-18): **D08A22 (switcher strips and mission card scale with the game picture like the native HUD); executable `67eb7bc2d189b38624879a25f9b8c76c5567aa40a61e357a5e07352f394d4546` is the regression baseline. Queued: D19G, D19F, D08O2B, D08AA, D24D, D26G.** Earlier (2026-10-18): **D19 (in-game OPTIONS: PC CONTROLS, DISPLAY, MODERNIZED in the original menu style, title and pause); executable `fb169a561aa15a979b4b10b4903dbd5758b17708ebe24b669f58966faf16760b` is the regression baseline, [note 145](documentation/145-d19-game-menu.md). Queued: D19G, D19F, D08O2B, D08AA, D08A22, D24D, D26G.** Earlier (2026-10-18): **D19D (menu keys: Escape/Backspace back, Enter confirms, V Square, wheel moves; Escape never quits); executable `08bba860a9171fe2d147e211e569a8de90e434d262600749c476f4caf6b7e9fe` is the regression baseline, [note 144](documentation/144-d19d-menu-keys.md). Queued: D08O2B, D08AA, D08A22, D24D, D26G.** Earlier (2026-10-18): D30 (recomp.board listing: `.recomp.json` claims our row; README badge). Earlier: **Latest accepted job (2026-10-18): D19E (menu close-out: taps never lost during loads or on LOAD GAME, menu over the spinner one image sooner); executable `0092e2b261b333e0f1848e77b6a6a824079efbaba886e2fb158b3b9023e51aaf` is the regression baseline. Queued: D08O2B, D08AA, D08A22, D24D, D26G, D19D.** Earlier (2026-10-18): D19C (more responsive original menus over the demo); executable `1e1a4795ab8af038f9c95b50d2159cab10bfb1f4a363d84b1ac741025e3d6828` is the regression baseline. Queued: D19E (loading-spinner menus and full menu sweep), D08O2B, D08AA, D08A22, D24D, D26G, D19D.** Earlier (2026-10-18): D17U (smooth loading screens); executable `e1d32dc00d9b2e870f5c1aab4b3e4a21bb74b242c20c7483d4f6eeed7011f9fc`. Earlier (2026-10-18): D17T (smooth title menu and attract demo); executable `7ab8877528b05a46a1e793556660ab6cf09c538d93c7b2f1e6cb5bb744ce9829`. Earlier (2026-10-09): D08G6 (`dntlod` fun cheat); executable `74cec66e398217530d0b8abc3fa0ccfe06308f6b73a17e5aafa628b3f0f2a540`. Earlier (2026-10-09): D08A20 (challenge item HUD, option A - 14x14 icon in a square); executable `a047b37bbb833b84902a3ad344fff2e16c22ae3dc0093ad441d80c3eb9235a95`.** Earlier (2026-10-09): D08A21 (14x14 HUD item icons; the 16x16 versions kept in `recomp/assets/ui/items/16px/`); executable `72429e350806e0639f36e50cff0cb969f18df1662a2336794e17bd2263614c21`.** Earlier (2026-10-08): D08A12 (modern dynamite: unlit until fire, switch away freely, next stick drawn after a throw); executable `2d54e00b64bcf38917e41db47805338f75977b0b63a0868cb962242ffaaadb9d` is the regression baseline. Queued: D24D, D26G.** Earlier (2026-10-08): D08A19 (used mission items: USED and the green tick); executable `d67705eba48232029a90647cc781f3201d0aae29799678466b2b5b9337b5dbe8`. Earlier (2026-10-08): D08Z2 (mantle pose; frozen legs after a corner bump); executable `bfd41760f9c66f2f03cf859f820f7b7d27cd8991e8ce1f304f5456ea29bf8986` is the regression baseline. D08Z3 (modern landing) accepted 2026-10-08; executable `11187493c04ae830482c47c93b97ac332fbfce1de95f8eedaa2f8637d7fe164e` is the new regression baseline. Queued: D24D, D26G, D08A19.** Earlier (2026-10-08): D08Z1 (jump wall slide); executable `3f909c9f2cc4e5b09ba6faab5129ec9ae0ff938c4735e264ac67a66405c1ed34`. Earlier (2026-10-08): D08A17 (power-up countdowns); executable `8f338cde1c2dc4cf73da747621cffafe2478512f6419078a41d11b0d3b9268a9`. Earlier accepted jobs (2026-10-08): D08A14 (death ends steroids), D08A15 (heartbeat restart; a pickup mid-run stops steroids) and D08G4 (inventory cheats give full armor); executable `87fe38d4f0ea8560312f53171345c207f332e26b6f4d2ed7220e1afae66ba472` is the regression baseline.** Earlier: D08J2 (pole/chain A/D direction), D08U2 (climb off a ladder past an enemy), D08O3 (E in water keeps the weapon) and D08O2A (natural swim-fire pose v2), 2026-10-07.** Previous baseline `e8eebb809c3d5a4b29779f11f0c9db55efcd846dc5c71b39d5a59d43158eb08e` (D08U2). **D08J2 (pole/chain A/D direction) Accepted 2026-10-07**: executable `129a64f2df3f5395f2d3485a310a03d74c85f9b1086c7dab37fee59277c7968b` is the current regression baseline ([note 122](documentation/122-d08j2-pole-chain-sidestep.md)). Todo: D08J4 (ceiling monkey-bar drops, UI slot 3), D08J3 (free camera while climbing). Previous baseline `e75b50f156137fa2377e4643407b2efbd16f2e976fa4d697afcbceb228e2e554` (D08O3). **D23E (western-town stutter) Accepted 2026-10-07**; **D08O2A Accepted** ([note 119](documentation/119-d08o2a-natural-swim-fire-pose.md)), **D08O3 Accepted** ([note 120](documentation/120-d08o3-e-in-water.md)); **D23F (fast CPU timing) Accepted 2026-10-05 and now the Modernized default**; executable `e0737a9f712aa5622d1b057ee5071e12c33cc9a18de8e6d40ee8eee31083f966` (includes D23E), [note 104](documentation/104-d23e-busy-scene-stutter.md), [note 105](documentation/105-d23f-fast-timing.md). Next suggested: D23G (finish the fast path) and D17S (auto frame-rate default).

**Accepted 2026-10-22: D08AD, full third-person walk/run cycles in deeper
shallow water. Baseline executable `9bf9a7ff60c818149978f0a4317b7ff4f6464c2943a1bd26b08c5999d6030c68`.
D08AE Done: deep-water entry and shallow-water regression accepted by the user.
D17R2 Done: current slot 8 sky-pass omission fixed and user-accepted; note 197.**

### D36H5 - No-body arms and weapons polish, exposed shoulders first

**Status: Done (accepted contact-arm scope; closeout authorized 2026-10-28). Dependency: D36J2 (Done). Related: D36G/H/H1-H4/I/K, D14B.**

User's highest concern: camera shots that expose Duke's disembodied shoulders or
upper-arm ends. No solution is assumed. Begin with a reproducible shot/motion
inventory across look extremes, FOV, weapon poses and camera displacement; name
the actual part and owner producing each exposed end before changing geometry.

Compare bounded remedies such as pose/framing adjustments, limited geometry
coverage and authored first-person arms only where evidence justifies them.
Do not conceal defects by narrowing FOV, restricting free look, restoring an
unwanted body or globally hiding useful arms. Read accepted notes 257 and 265
before presentation or mesh/material work. Preserve accepted weapon grips,
silhouettes, aim and native interaction contacts.

Original broad acceptance matrix (unrun portions carried to D36H6): no
unexplained shoulder/upper-arm cut ends in the verified shots;
connected readable arm chains, stable support-hand contact and controlled elbows
through idle, walk/run, crouch/jump, kick overlap, draw/holster/switch, fire/reload/
throw and equipment-to-interaction handoffs. Cover all base weapon records,
upgrades, empty hands and held mission items; include default/60/80/90, aspects,
lighting/effects, near-world clipping and 60/120 replay. Retain labeled before/
after stills and continuous motion, rejected experiments and explicit untested
routes. Native gameplay, third person, reflections and Vanilla stay unchanged.
Human visual acceptance is required; screenshots alone do not certify motion.

2026-10-28: user accepted the dedicated traversal contact rig and selected
expansion to all interactions, highlighting current slots 6 and 7. The shared
rig now covers all nine established contact owners, adding Push/Use/Mirror to
Ladder/Pole/Wall/Overhead/Mantle/WaterExit. Native hand contacts and world depth
remain authoritative. Native-hook tests cover the added actions and both
costume maps; private natural routes verify use gestures and traversal.
See [note 305](documentation/305-d36h5-contact-arm-rig.md) for the accepted design
and [note 306](documentation/306-d36h5-interaction-arm-coverage.md) for expanded
coverage and the future-report repair guide. The user accepted the expanded
contact-arm result and explicitly authorized closeout. Broader unverified
weapon/item/effect/campaign coverage transfers to D36H6.

### D36H6 - Remaining first-person arm coverage and reported exceptions

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependency: D36H5 (Done).**

Retain the unrun portions of D36H5's original broad matrix: all weapon records
and upgrades, held items, empty-hand locomotion, swim/flight and lighting/effect
variants. Investigate rare interaction selectors/callbacks and scripted camera
variants only after establishing their actual natural routes and owners.
The accepted contact rig is the baseline, not a reason to rewrite unrelated
presentation domains. A future user report can identify an activity or current
slot; begin with the repair guide in [note 306](documentation/306-d36h5-interaction-arm-coverage.md).

Preserve the isolated overhead 120-Hz save/load halt as an unresolved
observation. If it recurs, retain the failing private save and compare that
exact state before assigning a cause. Twelve restoration cycles and a full
route repeat passed; neither a fixed bug nor an arm regression was established.
Acceptance for any selected slice requires labeled natural-route evidence,
appropriate ownership/native regressions and user visual review. No work starts
merely because this follow-up is registered.

2026-10-28: selected by the user. A fresh 60-Hz unarmed load omitted the accepted
arm lowering until a weapon draw allocated scratch, exposing upper-arm ends.
The accepted repair allocates that existing scratch at the first eligible arm draw.
The new cold-start actual-hook regression fails before and passes after the
repair, across both costume maps. Player build and controls/input/aim/near/save
suites pass. Private base/upgrade, held-item, empty-hand/flight and swim routes
are recorded in [note 307](documentation/307-d36h6-arm-coverage.md), with fresh
60/120 restoration comparisons. User accepts significantly improved quality,
superb weapons, and brief costume/held-item/interaction testing, and explicitly
authorizes lock-in and closeout. D36H6 is Done for this accepted repair and
coverage pass. Unrun combinations and the isolated overhead halt remain recorded
limitations, not claims of exhaustive verification. No next job selected.

### D36H7 - Proportional contact arms with shoulder reach

**Status: Done (user-accepted; closeout authorized 2026-10-28).** Selected 2026-10-28. Reduce excessive interaction and
traversal arm extension by allowing bounded virtual-shoulder travel toward
native hand contacts. Preserve hands, connected elbows, native gameplay,
world depth, hidden shoulder ends, accepted combat arms, legs and camera policy.
Verify both costume mappings, all nine contact owners, look/FOV extremes and
private gameplay/replay samples. User visual acceptance received 2026-10-28.
Evidence: [note 312](documentation/312-d36h7-proportional-contact-arms.md).

### D36H8 - Run-jump mantle across water: extended arms flicker (slot 11)

**Status: Done (user-accepted 2026-11-03; fix: empty arms also admitted over the neck, [note 306](documentation/306-d36h5-interaction-arm-coverage.md) D36H8 section). Dependencies: D36H5, D35G, D08X.** Fixture: the player's UI
slot 11 (re-saved 2026-11-02 in front of a body of water); test on private
copies only. Route: run (Shift + W) to the ledge, Space to jump, then hold E
at once to mantle onto the far ledge. While Duke's arms are extended for the
grab they flicker; the user wants the arm model robust in this situation.
Read the D36 audit ([note 257](documentation/257-d36-first-person-presentation-audit.md))
and the D36H5 design and repair guide
([note 305](documentation/305-d36h5-contact-arm-rig.md),
[note 306](documentation/306-d36h5-interaction-arm-coverage.md)) first:
identify the actual presentation owner of the extended-arm pose (airborne
ledge grab D08X, first-person mantle D35G or the contact rig) and the slot
contents per frame before changing anything, then fix the cause (clipping,
near plane, depth, pose handoff or a frame where the arms are dropped) for
every airborne grab and mantle, not this ledge only.

**Acceptance:** the slot 11 route shows no arm flicker at 120 and 180 Hz,
repeated grabs from several approach speeds; other mantles, ledge hangs and
water climb-outs (D35G, D08X, D08V coverage) unchanged; Vanilla unchanged;
the user's playtest.

### D36H9 - Ledge hang first person: upper arm flicker and legs-only body (slot 9)

**Status: Done (user-accepted 2026-11-04; the flicker fix plus legs moved back to a sliver; [note 306](documentation/306-d36h5-interaction-arm-coverage.md) D36H9 section). Dependencies: D36H8, D35G, D08J7A.** User, reviewing D08J7C
(video `Video_2026-11-04_08-54-07.mp4`): when mantling, the arms flicker, for
example from the same save slot when jumping to grab the ledge and pressing W
to climb up; the disembodied legs also show in this view. Slot 9, first person, unarmed: jump
catch, hang 149, look down and turn right along the wall; an upper arm pops
in and out at the side of the view, and below the eye only the legs (and the
holstered pistol) are drawn, no torso.

Reproduced 2026-11-04 on private copies at the 180 setting (Xvfb, 60 fps
recording, `recomp/analysis/d08j7/flickrec.py`): the same intrusion on the
D08J7C candidate and on the D08J7B build
(`ca7d1a22bf575a6ee4d7a3c010338e6f6d641e698e416a6b1bfa540fb90aa9ab`), so it
is not a D08J7C regression. Likely the mechanism of note 257 and D36H8: a
whole limb part shown or hidden as its origin depth or the eye envelope test
changes with the view, here the hang's raised arms beside the eye. Identify
the actual owner first (D35G Mantle presentation, D36H4 body path or the
D36H5 contact rig; notes 257, 305, 306), then make the hang arms continuous
(hidden or shown, never popping) and decide with the user what the hang
shows when looking down (legs alone read as disembodied: hide them, or add
the torso). Test the slot 9 copy and the D35G alley hang at 60/120/180,
looking down and sideways; shimmy, pull-up and drop; third person and
Vanilla unchanged.

**2026-11-04 decision.** User, on what the hang shows when looking down: Duke
could get a torso here too; after the options (D14E already draws the
pelvis and vest on the ground, not in hangs) the user chose instead to keep the
dangling legs and fade them out only while looking down in a hang, likened
to Duke turning transparent in a tight spot. Plan: in first-person ledge hangs
(grab, hang, shimmy) the legs and pelvis use the game's own close-camera fade
(`first_person.inc` notes it: render context `0x800d67a8` +0x48 semi-transparent,
+0x4c blend, colors and GTE back color darkened), scaled by downward pitch so
they are solid looking ahead or sideways and fade smoothly to nothing looking
straight down; back to solid as the pull-up brings the knee onto the lip. The
upper arms go through the near-plane polygon clip path instead of whole-part
rejection, so they never pop. Thresholds tuned in game at 60/120/180 and 60-90
FOV; Polymorph and Classic checked; third person and Vanilla unchanged.

**2026-11-04 implementation (Needs playtest).** Owner: the D36H5 contact rig
(Mantle). Three causes, each fixed game-wide for the Mantle owner: (1) the hang
draw calls the list iterator 0x8001ca4c inside Duke's draw (ra 0x80075810) and
the hook took it for the object loop's step, dropping first-person ownership
mid-draw; a call below the actor-entry stack frame now keeps it. (2) The rig's
shoulders were anchored in camera yaw, so turning the view in a hang swept an
upper arm across the eye as a near slab; in Mantle they follow Duke's heading
with the camera pitch. (3) The eye itself alternated 84 units per tick: the
native solver's ray from Duke's pivot to the point ahead of the eye hit the lip
at alternating positions. The fully blended Mantle eye now takes the requested
delta through the existing 0x8002a038 easing hook (no new hook, no codegen
change, savestates unaffected), and ledge hangs place the eye 128 units behind
the root along Duke's heading, keeping the accepted framing (both hands on the
lip). Legs: the third-person body's screen-door coverage, solid to 45 degrees
down, gone at the 60-degree look limit, in hangs and pull-ups; solid standing.
Rejected: the game's own B+F/4 close-camera blend (a binary hide at this pitch
range) and the solver bypass without a setback (hands left the view).
Evidence: slot 9 slow pans at 60/180 without the per-tick corner flicker
(per-frame skin-pixel counts on Xvfb recordings); D35G alley hang 60/120/180
look-down, pan, shimmy, pull-up; third person and `--vanilla` hang unchanged;
D36H8 slot-11 mantle 120/180 continuous and identical to an A/B run with the new
switches off. Native controls 147 groups (new D36H9 group), input, aim and near
suites, Python profile and input suites pass. Limits: pitch-based fade; legs
return solid when Duke stands, not exactly at the knee; the setback is a
measured constant; only Polymorph checked (the plan's Classic and 60-90 FOV
checks were not run). Developer A/B switches: `DNTTK_FP_HANG_EYE=native`,
`DNTTK_FP_CONTACT_ARMS=camera`, `DNTTK_FP_HANG_LEGS=solid`. Executable
`a87d304b36c72636bab815b3367ecc7ec3e974701ce7d22d63f17a9034a78ec4`.

**2026-11-04 revision 1 (Needs playtest).** The user rejected the leg view
and asked for the hanging legs back pending a decision; the arms had also
changed, with Duke's disembodied shoulders now clearly visible. Both reverted to the earlier presentation: the legs
are solid dangling legs again (fade kept only as developer A/B
`DNTTK_FP_HANG_LEGS=fade`), and the contact-rig shoulders are camera-anchored
again (body-heading frame only as `DNTTK_FP_CONTACT_ARMS=body`). Kept: the
draw-ownership fix and the steady hang eye. Slot 9 slow pans at 60/180 still
show no per-tick arm flicker; native controls 147 groups pass. The leg
treatment waits for the user's decision. Executable
`0434285d96aba58fdb4980f75fd122a3fdb76f5206127a32120f0bb22c5b4ed6`.

**2026-11-04 revision 2 trial (Needs playtest).** The user asked to try
moving the hanging legs back about 4 inches as seen on the screen. In a ledge hang the dangling leg rig moves a
further 140 units back along the view heading (the D36J5 leg setback, plus
140): at FOV 90, the legs' depth and a 27-inch 16:9 screen, about 4 inches
toward the bottom of the screen. Looking straight down (the 60-degree limit)
they now sit just below the bottom edge; before, their top was about 29% up
the screen. Developer tuning only: `DNTTK_FP_HANG_LEGS_BACK=<units>`. Pull-up,
standing legs, arms and eye unchanged. Executable
`074ace53ff13ae7826f85864ace7ae2af884c2254a248c187ef365d6dd08ed7e`.
Iterated the same day: forward an inch, then only a sliver of leg showing.
Measured leg top above the bottom edge at the
60-degree look: 0 units 25.5%, 30 15.3%, 60 9.7%, 80 4.5%, 88 2.3%, 92 1.0%,
105 and 140 none. Now 88 units (a sliver). Executable
`89fe6df1b40ee15028a96d25041714ba39a988eba9c7c01de6d1d3d2e47b2ebe`.

**2026-11-04 accepted and closed.** User accepted; the job proved simpler
than expected. Shipped:
the nested-draw ownership fix, the steady Mantle eye (requested delta through
the easing hook, 128-unit hang setback) and the hang legs 88 units back (a
sliver at the lowest look). The leg fade and body-heading shoulders were
rejected and stay off (developer A/B only).

### D36H10 - Water exit first person: the arms vibrate climbing out of the water (UI slot 12)

**Status: Done (user-accepted 2026-11-05; fix: the pull-up's four animation channels in step, [note 306](documentation/306-d36h5-interaction-arm-coverage.md) D36H10 section); user (2026-11-05): the very next job (after the D10H4 /
D10H6 closeout). Dependencies: D36H9, D35D1.** User: in slot 12, when
climbing out of the water, Duke's arms vibrate; possibly a small side effect
(unsure). Quick look on a private copy of
UI slot 12 (runtime 11; `recomp/analysis/d10h4/slot12.py`, W+E): Duke stows
the weapon (upper 6, 0, 122), then the water exit runs (mode 8, anim 140,
first-person action water-exit then mantle, about 1 s) and he walks off. No
fire is held and the WEAPON FEEL code does not act (0 boosted updates), so
it is not a D10H side effect. Unconfirmed hypothesis: the D35D1 revision 2
class, arms anchored to the last 30 Hz tick while 120/180 Hz redraws
interpolate the eye. Start from notes 305 / 306 (AGENTS.md first-person arm
rule): identify the presentation owner of the water-exit and mantle arms,
trace hand screen positions across redraws at 180 Hz, fix game-wide, keep
D36H9 and D35D1 unchanged. Preserve the user's slot; test on copies.

**2026-11-05 implementation (Needs playtest).** Owner as drawn: the contact
rig (WaterExit, then Mantle), but the rig was not at fault: its native hand
targets rocked. Duke's pose comes from four animation channels (legs, right
arm, left arm, chest/head). D08J7B scaled the runner time of channels 0 and 1
only (1.6x pull-up); channels 2 and 3 ran at the original rate and were then
synced to channel 1 by frame offset (0x8005a11c), keeping a stale previous
frame each time channel 1 crossed a frame first. Per tick the body-frame hand
went 199, 118, 226, 224, 22, 112 units forward (native speed: one smooth heave
per frame). `pullup_advance` now scales channels 2 and 3 too (ra 0x8005a75c /
0x8005a7bc, sp+0x14 / +0x16, a3 2 / 3), once per update, only while that
channel plays 140 (armed, the gun arm's own clip stays unscaled). Fixes every
pull-up, ledge or water, first and third person. Evidence: private slot-12
copy at 180 Hz (present trace, channel dumps, Xvfb recordings fix vs
`DNTTK_PULLUP_SYNC=off`), D35G alley ledge channel dumps; end position, yaw
and clip length identical; native controls (152 groups, D08J7B group now
covers all four channels and Vanilla), input, aim and animation-save checks
pass. Not done: 60/120 recordings (the defect is per game update, independent
of the presentation rate), slot 9 hang and armed one-handed pull-up recordings,
a readable third-person view (the slot-12 spot is dark under water). Needs
the user's playtest. Scripts and evidence: `recomp/analysis/d36h10/` (local).

### D36H11 - Freezer first person: the left (support) hand does not touch the weapon

**Status: Done (user-accepted 2026-11-07; fix: Freezer support grip held on ready clip 29 key 0 and seated 30 up / 40 toward the eye, implementation below). Dependencies: D36H, D36H1.** User,
2026-11-07: the left arm on the Freezer does not connect to the weapon.
Read the D36 audit (note 257) and the D36H5 notes (305, 306) first, per
AGENTS.md.

Initial research (2026-11-07, no code changed):
- Owner: in first person the left arm is a `DisplayArm` support grip
  (`recomp/src/ttk/first_person.inc`, `support=slot==3 || (slot>=5 && slot<=11)`),
  posed from the Freezer's own two-handed pose with its display scale (1.4,
  note 257 "seeded grip") about the unchanged right-hand anchor. Running uses
  the Gatling's reference clip (29) and the full walking grip (slot 7 / 11
  branch). Unlike the Gatling (D36H1 palm shift onto the underside) and the
  Energy Weapon (housing clearance), the Freezer has no per-weapon contact
  correction.
- Seen in a private offscreen capture (UI slot 12 copy, LEVEL0, 16:9, FOV
  90, 60 Hz; `recomp/analysis/d08a32/integ/shots/freezer-arm/`, local): at
  idle the left glove floats left of and below the gun body with a visible
  gap; while firing the left arm swings further away to the screen's bottom
  left. Running looked close to idle. Not checked: third person, crouch,
  swimming, jetpack, other FOVs, high refresh.

Likely route (to confirm): a Freezer support-palm contact like D36H1 (move the
whole left chain onto the housing, endpoints solved, the right hand and weapon
framing untouched), and a hold of the ready support grip through the firing
keys if the firing pose is what pulls it away (as the Flamethrower / Energy
contact does with key 24/2). Try a measured offset with the user first
(simple tuning before rigs).

**Acceptance:** the left hand stays on the Freezer at idle, walking, running,
firing (tap and held) and looking up/down, at FOV 60/90/120 and 180 Hz; the
accepted barrel/tip framing and every other weapon unchanged; Vanilla
unchanged; the user's playtest.

**2026-11-07 implementation (Needs playtest).** Measured on private runs: the
Freezer's ready upper clip is 29 (the Gatling's), firing switches to clip 34,
and clip 34 is what throws the left arm to the bottom-left of the screen.
`display_arm_matrix` (`recomp/src/ttk/first_person.inc`) now, for slot 11
only: (1) holds the left chain on the ready grip, clip 29 key 0, through idle,
firing, running and crouching (the same mechanism the Flamethrower / Energy
contact uses with 24/2; right arm, events and recoil stay live), and (2)
translates the whole left chain 30 camera units up and 40 toward the eye
before the endpoint solve (D36H1 style), seating the glove against the
housing's left side. Moving it right instead hides the glove behind the
housing (the weapon paints over the arm), so contact is side contact.
Developer overrides: `DNTTK_FP_FREEZER_HOLD=anim,key` (`-1,-1` = native) and
`DNTTK_FP_FREEZER_SHIFT=x,y,z`. No other weapon, third person, geometry,
save, preference or framework change.

Evidence (private offscreen runs, UI slot 12 copy, LEVEL0, 16:9; local
`recomp/analysis/d36h11/`, before/after in `research/before-after/D36H11/`):
idle, fire (0.15 s and 0.5 s held), settle, look down, look up, run, crouch
and crouch-fire at FOV 60/90/120 (60 Hz) and FOV 90 at 180 Hz all keep the
glove on the housing; the native control row (overrides off) shows the
glove leaving the weapon while firing and crouch-firing. `ttk-input-test`
passes. Executable
`5f5e4eaefdd742983930274ffea1344260b374d2371461dfb5f5054a8d83d83e`.
Limits: sparse frames, not continuous motion; tap fire, swimming, jetpack,
ladders and the third-person view not checked; no live Vanilla sweep (the
first-person display arm path is a Modernized feature and Vanilla code is
untouched). The left arm no longer runs its native running swing with the
Freezer (it holds the grip, like the Energy Weapon).

### D36I1 - Slot-5 hair-adjustment hands popping in first person

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D36G/I (Done). Related: D35N, D17AB, D14A-C.**

User selected immediate implementation: current UI slot 5 faces a mirror;
interacting shows Duke adjusting his hair in the reflection while the primary
first-person hands pop in and out. Register and investigate this bounded polish
job using private save/card/settings copies and the accepted D36 audit.

Scope: diagnose native Mirror arm admission and clipping; correct abrupt
whole-part disappearance while preserving native animation, reflection, world
occlusion, interaction timing, weapon return, third person and Vanilla. No new
arm assets or unrelated presentation redesign. Acceptance: compare slot-5
entry/active/exit and repeat use; verify all six arm parts, reflected versus
primary ownership, look/FOV changes, load/view transitions and 60/120 replay.
Keep evidence limits and user visual acceptance separate. The user accepted
the candidate and authorized lock-in and closeout on 2026-10-28.
[Note 299](documentation/299-d36i1-mirror-arms.md) records verification and limits.

### D36J - Coherent body and quick-kick leg presentation

**Status: Done (user-accepted 2026-10-26). Depends on D36G/D36H.**

Implement the accepted [D36J audit contract](documentation/257-d36-first-person-presentation-audit.md#d36j---coherent-body-and-quick-kick-leg).
Explicit lower-body polygon clipping and plain left-leg Q presentation
(user correction), with separate right-leg door ownership; preserve weapon framing, Q hit/damage/timing, door 116,
view choices, restoration, lighting, performance and Vanilla. Candidate evidence
and limits: [note 261](documentation/261-d36j-body-and-kick.md). Build/native
checks and private live routes pass within their documented bounds. User accepts
the plain left-leg revision and authorizes closeout, commit and push. D36K/L
are not selected.

### D36J1 - Full-body first-person quick-kick investigation

**Status: Done (no-body prototype user-accepted; closeout authorized 2026-10-28). Dependencies: D36G/J, D14A-E/E1 (Done). Related: D12A-C, D36K/L.**

User requests a new deep investigation and evidence artifact before choosing a
refinement. At FOV 80/90, downward Q appears to originate near Duke's shoulder;
jump + Q exposes torso and appears to originate above the belt. These are user
reports, not newly reproduced results. Preserve accepted plain left-leg Q and
separate native right-leg door kick. D36J acceptance remains historical.

Initial deliverable: stand up the job and standalone investigation artifact.
Research scope: trace camera/pelvis/leg ownership, projection, depth and pose;
review published modern FPS/full-body first-person practice with named examples
and source limits; capture matched baseline and controlled experiments for fixed
repositioning, hip-relative angling, pitch/phase blending and airborne clearance.
Evaluate the user's low/downward versus high-kick proposal without assuming a
pitch-only rule or mesh replacement is the answer.

Acceptance: artifact contains reproducible screenshots and motion sequences,
source-backed diagnosis, experiment results including rejected alternatives,
recommended solution with tradeoffs, regression evidence and explicit gaps.
Cover default/60/80/90, down/level/up sweeps, stand/walk/run/crouch, jump ascent/
apex/descent/landing, kick start/extension/retraction/repeat/cancel, short/long
weapons and costume mapping. Sample 4:3/16:9/21:9, 60/120 replay, near walls,
D14E1 corner guard, lighting, view/load transitions and door kick. Preserve Q
hit reach/damage/timing/sound, native matrices, weapon framing, free look,
reflections, third person and Vanilla. Record all untested combinations.

User subsequently selected a no-body prototype: hide ordinary first-person
body while preserving arms, weapons and temporary Q/door legs. Compare unchanged
kick geometry at FOV 60/80/90 before proposing pose changes. This is an opt-in
prototype. User playtested and accepted the no-body direction. Closeout covers
this bounded prototype and its evidence; default integration and remaining
polish/research are split into D36J2, D36H5 and D36J3 above. The original broad
research matrix below is historical scope, not a claim of exhaustive completion.
Use private test state; captures and retail-derived assets remain local.
[Investigation contract](documentation/303-d36j1-quick-kick-research.md) and
[standalone artifact](documentation/artifacts/quick-kick-realism.html).

### D36J2 - Integrate no-body as the Modernized first-person default

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependency: D36J1 (Done, accepted prototype).**

Promote the accepted no-body direction into ordinary Modernized first-person
launches without requiring the experimental environment flag. Decide and document
any retained diagnostic body comparison route; do not add a player setting
without a concrete need. Preserve arms, weapons/items, temporary Q and native
door-kick presentation, complete third-person/reflected Duke and Vanilla.

Acceptance: normal launcher uses no-body first person; verify mirror reflection,
door kick, swim, jetpack, ladder/pole/wall/overhead/mantle/water-exit, held items,
view changes, pause/load/restart and kick cancellation. Check default/60/80/90,
supported aspects and 60/120 replay. Retain gameplay matrices, collision, aim,
attack timing/damage/sound, save compatibility and D14E1 unsafe-eye protection.
Record actual action/equipment states and visual coverage limits. Update manual,
artifact and tests appropriate to the final integration. Broad shoulder/arm
redesign belongs to D36H5; integration must not claim that concern resolved.

Accepted implementation and evidence: [D36J2 integration note](documentation/304-d36j2-no-body-default.md).
Ordinary launches use no-body; exact `DNTTK_FP_BODY=visible` is a one-launch
diagnostic comparison. Build/native suites and bounded live action/restoration
routes pass; user accepted the integration. Named coverage limits remain.

### D36J3 - No-body quick-kick motion and weapon-overlap polish

**Status: Done (revision 3 user-accepted; closeout authorized 2026-10-28). Dependency: D36J2 (Done). Coordinate with D36H5 (Done).**

Review the accepted Q under no-body presentation before deciding whether further
changes are useful. Preserve the actual plain left leg and separate native
right-leg door kick. Inspect chamber/extension/recovery, held/repeated Q,
cancellation and downward airborne views with short and bulky weapons. The
current visibility-only result is the baseline; no pose rewrite is presumed.

Acceptance: readable leg entry, strike and recovery without exposed cut ends,
objectionable thigh framing, sudden popping or confusing weapon overlap in the
verified matrix. Compare default/60/80/90, level/down/up and continuous pitch,
stand/walk/run/crouch, jump ascent/apex/descent/landing, costumes and supported
aspects. Keep exact hit reach/damage/callbacks, attack/impact timing, sound,
weapon framing, camera freedom and native gameplay joints. Check door action,
view/load/replay restoration and Vanilla. Retain motion/stills, source diagnosis,
measured cost if changed, and explicit limits. If unchanged Q passes review,
document that finding rather than introduce unnecessary animation changes.

2026-10-28: user accepted revision 3.
Q uses the same fixed H=256 presentation as weapons, keeping its size/framing
stable across world FOV 60/75/80/90. Entry/recovery easing remains; the rejected
adaptive hip translation is removed. Native door projection, weapon framing,
gameplay matrices, hit reach/damage/timing and sound remain unchanged.
Build, controls/input/aim/near suites, exact mesh-packet projection regressions
and bounded private motion/replay checks pass. [Note 308](documentation/308-d36j3-quick-kick-transitions.md)
records the accepted result, rejected revision and evidence limits. Closeout
includes authored implementation, tests, manual and documentation as
MusicMonsterMod. Remaining unrun combinations are not claimed certified.
No next job selected.

At the D36J1 closeout these three jobs were registered only. D36J2 was
subsequently selected; its current status is above. D36H5 owns the priority
shoulder concern. Original D36J1 research questions that remain useful transfer
to these scopes; unrun pose experiments are not claimed completed.

### D36J4 - Door-kick fixed display FOV

**Status: Done (user-accepted; closeout authorized 2026-10-28). Dependencies: D36J3 (Done).**
User reports the door-opening right leg stretches at wide FOV in current slot 10.
Route this camera-relative leg and its thigh attachment through the weapons/Q
fixed projection. Preserve native door timing/events, gameplay matrices, Q,
contact arms, third person, reflections and Vanilla. Reproduce using private
copies of current slot 10; compare FOV 60/default/80/90 and 60/120 replay.
Acceptance requires packet-level projection invariance, native guard regressions,
real door entry/action/recovery observation and user visual review.
Evidence and work log: [note 310](documentation/310-d36j4-door-kick-fov.md).

### D36J5 - Optional first-person legs with fixed display FOV

**Status: Done (user-accepted; closeout authorized 2026-10-28).** Selected 2026-10-28. Restore ordinary legs without
torso, sharing the fixed H=256 projection used by weapons and kicks while
retaining native animation and safe world clipping. Advanced > First-person
Legs defaults On, applies on Confirm and persists. Off retains kicks/arms.
Verify FOV stability, costume part mapping, view/action isolation, settings
round trips and unchanged native skeleton. User visual acceptance received 2026-10-28.
Evidence: [note 311](documentation/311-d36j5-first-person-legs.md).

### D36K1 - Connected unarmed jetpack arms

**Status: Done (user-accepted 2026-10-26). Dependencies: D36G, D36K, D36H4 (Done).**
Selected 2026-10-26: investigate backward-flight floating hands, stand up this
job, then implement. Source identifies the missing Jetpack arm clipping owner;
private slot-8 flight reproduces equipment 0 and backward animation 166.
Scope: admit native unarmed arm chains to safe world clipping during first-person
flight, preserving native flight poses and existing grounded arm framing.
Acceptance: connected visible arms backward/forward/strafe/hover and pitch;
preserve armed display, fuel/motion, global/action third person, Vanilla,
semantic costume mapping, draw cleanup, save/load and 60/120 replay.
User accepted. Implementation, tests and documentation
commit/push authorized. [Note 273](documentation/273-d36k1-jetpack-arms.md)
records source/depth evidence, implementation and bounded verification.

### D36M - First-person power-up looks: invisibility, invincibility, Double Duke

**Status: Done (user-accepted 2026-11-03; user direction: a light Quake/Doom-style screen tint per power-up on the D39 tint, [note 370](documentation/370-d39-screen-flash-framework.md) D36M section). Dependencies: D36J, D08A17.** In third person Duke turns
translucent while invisible and changes color with invincibility and Double
Duke; the first-person arms, legs and weapon do not. The user wants the
first-person view to show the same: translucent while invisible, the power-up
color for invincibility and Double Duke, for as long as each lasts (the
D08A17 countdowns already show the time). Find how the game marks the model
for each power-up (render flags, semi-transparency, color), apply the same
to the first-person body and weapon presentation (D36 ownership, note 257's
fade rules preserve intentional translucency), and keep the Bio Mask and
night-vision overlays correct. Vanilla unchanged.

### D47 - First shotgun shot smokes from Duke's left shoulder

**Status: Done (user-accepted 2026-11-08; closeout authorized; [note 422](documentation/422-d47-first-shot-smoke.md)). Dependencies: none.**
User: the first shotgun shot appears to fire (smoke and so on) from Duke's
left shoulder, seen in both first and third person, with the smoke appearing
there for no reason. Only the first shot is reported; seen in both views. User:
it has been happening for a long while, before D41B, so D41B did not cause it.
Find what places the
first shot's smoke (and whether the round or flash also starts there), and
whether it is original behavior or a regression from the recomp's aim,
muzzle or first-person work. Acceptance: the first shotgun shot's smoke
appears at the muzzle like later shots, in both views, confirmed by the user.

**Work log (2026-11-08, Needs playtest).** The status line had been
overwritten by D51's closeout text (af34de4); D47 was never started before
this. Lab `recomp/analysis/d47/lab.py`, private copy of UI slot 8. Cause:
the puff (effect `0x12`), D41B's muzzle light and the rounds use the muzzle
point player `+0xbc`. Duke's draw writes it (`0x80032364` in `0x800348d8`)
from the pose it draws. The gun call runs earlier, in the update, so a press
that finds the shotgun at rest reads the rest pose's muzzle, at the left
shoulder (Duke-relative -203, -257, -246). The next frame draws the gun aimed
(-374, -120, +68), so held shots are right. This happens on every press from
rest. It is the original code order, not a recomp regression: the same with
the original weapon timing, and the recomp never writes `+0xbc`. Fix
(`muzzle_settle.inc`, Modernized only): the gun call notes the old muzzle and
the live effects. At `0x80032bd8`, entered from Duke's draw right after the
muzzle write, the shot's puff moves onto the new muzzle, and its muzzle light
with it. Effects are drawn after the actors, so no live frame shows it at the
shoulder. The state is in guest memory, so the 120/180 Hz redraw workers'
copies (taken before that draw) make the same move. Only shots that left a
puff there are moved, i.e. the shotgun; the Desert Eagle, Gatling and RPG are
unchanged. Rounds and hits are unchanged. New entry hook `0x80032BD8`: one
generated file, codegen hash unchanged, saves load. After: the puff is at the
aimed muzzle on every press, first and third person, at 60 and 180 Hz (15
consecutive 180 Hz frames, none at the shoulder). Vanilla: disabled. Input
and aim suites pass; the controls suite stops at the known D14 HUD check.
Remaining: at 120/180 Hz the first game frame's redraws still light from the
old point. User playtest accepted 2026-11-08

### D48 - Steady left hand on the Gatling gun

**Status: Done (accepted 2026-11-08; [note 423](documentation/423-d48-gatling-steady-hand.md)).**
User request: steady Duke's left hand on the Gatling gun, which shakes violently
backwards and forwards when simply selecting and firing it; asked whether the
game intends it and asked for a much more professional animation. First establish whether the shake is the original firing
animation or comes from the recomp (first-person presentation, D36 arms,
recoil or aim work), in which views it shows, and what the right hand and
gun do meanwhile. Then hold the left (support) hand steady on the gun, with
at most a small recoil that follows the gun. Modernized only; Vanilla
unchanged. Read the D36 audit (note 257) and the D36H5 arm notes (305, 306)
first if the first-person arms own it. Acceptance: user playtest firing the
Gatling in first and third person.

**Done.** First-person left hand held on the ready grip (as D36H11).

### D36N - First-person viewmodel motion and grips

**Status: Done (user-accepted 2026-11-28; [note 572](../documentation/572-d36n-viewmodel-motion.md)); filed 2026-11-28 during D08A53 (the user judged the weapon animations one of the most important, most memorable visual aspects of the game, with much room to improve; on the Shotgun, held with the left hand under the gun, the user asked how other games present the same pose, as it lacks the robustness expected of a first-person shooter). Dependencies: D08A53.**

Today the first-person arms are the native third-person animation attached to a
weapon held still in front of the eye (D12/D36H): each segment's rotation comes
from the animation, and only the segment directions and the grip are fixed for
the camera. D08A53 removed the rounding noise, the run-start swing and the
forearm roll; what is left is how the original animation reads from the eye.

Scope: a purpose-built first-person rig, the arms and weapon moving as one
assembly, with deliberate, tunable motion layered on it. Candidates:

- weapon sway that lags behind turning and looking;
- a bob tied to the footsteps;
- a lift on jumping and a dip on landing;
- a sprint carry while running;
- grips posed for the camera, the Shotgun's support hand on the fore-end first.

The native animation keeps firing, reloads, throws and draws. Start with
research, with sources: how other shooters build and pose their viewmodels
(Doom 2016/Eternal, Half-Life 2, Call of Duty, Duke Nukem 3D/EDuke32 and
others). Bring the user options for the motion and the Shotgun grip before
implementing. Read the D36 audit ([note 257](../documentation/257-d36-first-person-presentation-audit.md)) and the D36H5 arm
notes (305, 306) first; keep D08A53's steadiness
([note 571](../documentation/571-d08a53-steady-weapons.md)). Modernized only;
Vanilla and third person unchanged; frame rate never changes.

**Acceptance:** the user picks the motion and grip designs from the research,
and their playtest finds the first-person weapons and arms clearly better than
D08A53's.

**2026-11-28 implemented (Needs playtest).** Selected by the user, including
the deep research; the research chose the design ([note 572](../documentation/572-d36n-viewmodel-motion.md)).

- **Research:** three studies in `research/d36n/` (local, about 19,000
  words): the released source of Duke 3D/EDuke32, Quake, Quake III,
  Half-Life, Source 2013, Doom 3 BFG, GZDoom and UT; the readable scripts and
  defs of games on this PC (Selaco, Doom 3 BFG, Ion Fury, Deus Ex; no game
  launched); and studio talks, interviews and real pump-shotgun technique.
  A private research page summarizes them.
- **Motion layer** (`recomp/src/ttk/viewmodel_motion.inc`): one pose about
  the grip carrying the gun and both arms, added to the D53G gesture in
  `prepare_display_matrix`, stepped once per live frame on the game's frame
  step and blended in redraws (`RenderState.fp_motion`). Layers: look sway
  (bounded, near-critical, no wobble), inertia (start, stop, strafe tilt),
  air offset from vertical speed, an eased landing dip from the impact (150
  ms down, 300 back), Duke 3D's U-arc step bob on the view bob's phase,
  eased to 35% while firing, a subtle run carry cut by any shot, a faint
  breath when still. Per slot: RPG halved, Energy Weapon only downward.
- **OPTIONS > GAMEPLAY > WEAPON MOTION:** ON (default), SUBTLE, OFF; live;
  profile schema 84, `run.py --weapon-motion`; Vanilla off.
- **Shotgun:** support chain held on its ready grip through ready, run, fire
  and pump; placed under the front of the fore-end with the knuckles round
  its side; the rack drawn (34-unit pull along the wood, 7 degree cant toward
  the center) from the clip 26 key progress, in place of the native pump that
  lifted the fist off the gun. At every WEAPON MOTION setting. A/B
  `DNTTK_FP_SHOTGUN_GRIP=0`; developer `fpgrip`.
- **Quarter-unit placement:** the GTE kept the viewmodel on a whole-unit grid
  (2.5 px stair steps at the grip). The view lock now gives `0x800292a0` a
  camera space four times finer with the same projection (rotation x4,
  offset in quarter units): identical pictures, motion steps 0.6 px.
  A/B `DNTTK_FP_SUBUNIT=1`.
- **Evidence** (lab `recomp/analysis/d36n/`, offscreen 180 Hz, private
  cards): walking 34-47 px side to side at 2560 wide, running 55-70 px, jumps
  54-87 px vertical; all 14 weapons at most 0.88 px rms and 8.7% reversing
  steps (vibration was 50-70%); stills of every weapon in every phase;
  Vanilla unchanged.
- **Tests:** `ttk-controls-test` 170 groups (new D36N group; the D08A53
  view-lock group had compared 0 with 0 and now checks the 4x factor),
  `ttk-near-test`, `ttk-input-test`, Python 293 OK.
- **Limits:** offscreen and Xvfb only; the feel, sizes and the Shotgun from
  the eye need the real display at 180 Hz. Grips other than the Shotgun are
  unchanged; crouch, swim and climbs ease the layer out; the muzzle flash is
  not view-locked.

**2026-11-28 user playtest, round 2 (Needs playtest).** The user approved
the new weapon motion. Fixed ([note 572](../documentation/572-d36n-viewmodel-motion.md) round 2):

- **Gatling and Buffalo wrist twisting** after switching while running
  without stopping: the D08A53 roll lock learned a weapon's rest roll only at
  rest. Each weapon now starts with its measured rest rolls (`arm_roll_seed`,
  confirmed in fresh sessions); the Gatling's arm holds at 0 degrees from a
  running switch (was 19-26) and the first stop moves it at most 5.6.
- **Energy Weapon tearing:** its 1.4x mesh fell back to a coarser sub-unit
  factor than the hand, so the rear housing covered Duke's right hand. One
  factor per frame now; the Freezer and RPG had the same exposure.

**2026-11-28 user playtest, round 3 (Needs playtest).** User: the Energy
Weapon's outer right-most section down the barrel still disappears, the only
issue left. The face sits about 2.5
degrees from turning away (the model has nothing behind it); the look lag,
bob and run carry crossed that. For the Energy Weapon only, the motion's
muzzle-down, muzzle-left and top-left rotations are softly limited (0.8, 0.5,
0.8 degrees) and its travel right to 4 units; stills sweeps confirm the face
draws at the limits ([note 572](../documentation/572-d36n-viewmodel-motion.md) round 3).

**2026-11-28 accepted and closed.** User accepted after round 3.
Done. The Energy Weapon's motion limit (round 3) is a safety net: the user
saw the same face vanish in its idle gestures and asked for a real fix,
filed as [D36O](#d36o---first-person-weapon-model-repair).

### D36N1 - Jetpack weapon motion and wrist shake

**Status: Done (user-accepted 2026-12-16; filed 2026-12-13).** Dependencies: D36N.

The user reported, while flying the jetpack in first person, the wrist
shaking (as it once did on the ground, fixed there) and the weapon sway
completely still. Use D36N's ground motion layer in flight, or a jetpack
variant of it (hover drift, thrust kick), and find the shake's source the way
the ground fix did (read the D36 audit, note 257, first).

**2026-12-16 implemented (Needs playtest).** Two gates left jetpack flight
(mode 10 on a flight clip, 163-170) out of the ground work
([note 572](../documentation/572-d36n-viewmodel-motion.md) section 11):

- **Wrist shake:** D08A53's exact arm pose (`exact_arm_mode`,
  `first_person.inc`) took modes 0, 1 and 9 only, so in flight the arms fell
  back to the rounded live skeleton, the cause of the old ground shake.
  Flight is admitted. Lab (offscreen 180 Hz, private cards, WEAPON MOTION off
  so only the shake shows): the Desert Eagle's wrist hovering 1.45 px rms
  (24% of the steps reversing), flying 1.6-2.1, now 0.00; Shotgun and
  Gatling 0.00 in every flight phase; take-off and the cut-out fall at most
  0.03 px.
- **Still sway:** the D36N layer's eligibility took ground and jump modes
  only, so its weight eased to 0 in flight (0.00 measured on every weapon).
  Flight is now airborne motion: look sway, inertia, the climb and descent
  offset (the gun lags low climbing, floats up descending, at most 6 units
  as in a jump), a bank into strafes, and a new **hover drift** in place of
  the footstep bob: a slow figure-8 (2.8 s, 1.8 units up and down, 1.4 side,
  a little pitch and roll), full while hovering, a third at flight pace.
  Weight 1.00 in flight on six weapons; the hover residual is smooth (0.2-0.5
  px, no reversing steps).
- **Evidence:** lab `recomp/analysis/d36n1/` (local): `probe.py` (cases
  `fly`, `flyshots`), `summ.py`; stills of the Desert Eagle, Shotgun and
  Energy Weapon hovering, climbing, descending and strafing (framed as on the
  ground); ground segments unchanged against the baseline within run-to-run
  noise. Player saves and profile hash-checked unchanged.
- **Tests:** `ttk-controls-test`'s D36N group gains a flight block (hover
  drift eases in and moves the gun, climb and descent offsets, strafe bank,
  drift gone on landing) and passes; the debug report adds `hover` and `air`.
  The test needed new link stubs first; it then stops in the D63 switch group,
  the same without this change, filed as
  [D59B](project.md#d59b---native-test-suite-links-and-passes-again-third-round).
  Python 349 OK.
- **Limits:** offscreen lab only; the drift's size and pace, and the feel of
  flight, need the real display at 180 Hz. Classic and EDuke32 jetpack schemes
  share the same mode and clips but were not run in the lab.

**2026-12-16 accepted and closed.** User accepted. Done. With D59B the whole
`ttk-controls-test` now runs to the end (181 groups, the D36N1 flight block
included).

### D36O - First-person weapon model repair

**Status: Done, user-accepted 2026-11-28; requested 2026-11-28 at the D36N
closeout: a proper fix of the weapon model, with a review of all the other
weapons for similar problems.
Dependencies: D36N.**

In first person the Energy Weapon's housing loses its outer right face
(beside the green panel, down the barrel) once the muzzle turns about 2.5
degrees left of ready, or less with the muzzle down, the top rolled left or
the gun moved right; the street shows through. The user saw it while
running (D36N rounds 2-3) and in the same spot during the Energy Weapon's
idle gestures (D53G inspect). D36N limits the motion short of it
([note 572](../documentation/572-d36n-viewmodel-motion.md) round 3); that
is a safety net, not a fix. The original models were built for the
original camera angles, so other weapons may have the same kind of gap at
angles first person now reaches.

Scope:

- **Diagnose first:** draw the weapon with back-face culling off (lab only)
  to tell a one-sided polygon culled when it turns away from a missing
  surface; identify the mesh, its polygons and textures.
- **Survey every weapon** (all 14 slots and the upgraded meshes): a lab sweep
  turning each one through about +-15 degrees in pitch, yaw and roll, and its
  motion-layer travel, at rest, at ready and in its idle gestures, flagging any
  frame where the background shows through the silhouette. Report the gaps
  per weapon with pictures.
- **Repair the models** properly: closed geometry with matching textures
  (purpose-built faces or meshes, shipped like the D08A51 grenade pack),
  following the accepted mesh art guide
  ([note 265](../documentation/265-native-mesh-art-style.md)) where new art is
  needed, validated in game. Energy Weapon first.
- Then remove D36N's Energy Weapon rotation and travel limit
  (`motion_slot_shape`) and confirm the full motion.

Keep: Modernized only (Vanilla and third person unchanged unless the repair
is shared and identical there; decide and document), D08A53 steadiness, the
D36N motion and the D53G gestures. No sliding hits, frame rate never changes.

**Acceptance:** the survey's report of every weapon; the repaired weapons
show no gaps through the sweep, the motion and the idle gestures; the user's
playtest confirms the Energy Weapon at any angle.

#### Work log

**2026-11-28 - diagnosis, survey and fix (Needs playtest).**
[Note 573](../documentation/573-d36o-weapon-model-survey.md).

- Diagnosis (lab `DNTTK_VIEWMODEL_CULL=both` and a culled-face log): the
  Energy Weapon's vanishing section is one textured quad of its housing,
  folded along its diagonal. The renderer, like the original's NCLIP, judged
  a quad by its first half (0 1 2) alone; a few degrees from ready that half
  faces away while the other (1 3 2) still faces the eye, so the whole face
  was dropped. The model is closed (every edge shared twice, consistent
  winding): not a missing face.
- Fix (Modernized, `near_clip.cpp`, every weapon): the D17BE rule for world
  props now covers the held weapon: such a quad is drawn as its front half.
  Whole back faces stay culled, planar faces unchanged. Developer A/B
  `DNTTK_VIEWMODEL_FOLDED=0`; near report `viewmodel_folded`. D36N's
  Energy Weapon motion limit (`motion_slot_shape`) is removed; its D53G
  down-only rule stays.
- Hole detector (lab `DNTTK_VIEWMODEL_CULL=mark`): still-culled faces drawn
  first in a color that encodes the record, so visible color means the
  background shows through the silhouette.
- Survey, 14 weapons (the upgrades share the Flamethrower, Gatling and RPG
  models), 35 held poses each to +-15 degrees and the motion layer's travel
  corners, plus the three idle gestures: with the fix every weapon 0-1 px
  except the Crossbow and Freezer; before, the Energy Weapon up to 897 px,
  the Shotgun 72 and the RPG 88 (both pitch +10). Energy Weapon gestures at
  every second update (270 frames): about 90 with holes before (including
  the gesture ends the user filmed), 0 after. Full motion with the limit
  removed (running, jumping, hard turns, looking up and down): Energy Weapon
  0 in 60 frames.
- Freezer: no defect (its translucent ice crystals). Crossbow: an opening
  beside the trigger that reads as authored, left for the user to decide.
- Tests: new `ttk-near-test` D36O group (fails with the fix off);
  `ttk-controls-test` 170 groups, `ttk-input-test`, Python 293 OK. Found:
  the legacy `DNTTK_UNIFIED_GEOMETRY=0` pass of `ttk-near-test` fails at the
  D17AH sky group on the committed code too.
- Remaining: the user's playtest of the Energy Weapon at any angle (idle
  gestures, running, jumping, turning); the Crossbow decision.

**2026-11-28 - round 2: the corner above Duke's right hand (Needs playtest).**
User, after the first fix: still blinking while walking and turning (video
15:20), at the corner above the top left of Duke's right hand. Not a
culled face (hole detector 0): the viewmodel was painted by mean depth with
no depth test, and the white bracket and the housing face beside it swapped
order between game frames and redraws. The held weapon and arms are now
depth-tested among themselves in a thin depth slice nearer than the room
(Modernized; kick leg and Bio Mask keep their painter places; developer
`DNTTK_VIEWMODEL_DEPTH=0`). Every weapon's rest picture checked, the kick
leg still behind, a wall and a tree at contact still behind the gun. Tests:
near (D36O group extended), controls 170, input, Python 293 OK. Remaining:
the user's playtest (walking and turning with the Energy Weapon; the blink
was not measured away in the lab).

**2026-11-28 - closeout (Done).** User playtest: working, with the new
animations judged professional on every weapon. User accepted. The Energy Weapon holds up while
walking, running, turning and through its idle gestures. Not changed: the
Crossbow's opening beside the trigger (reads as authored; a possible
follow-up if the user wants it closed).

### D36P - First-person time-machine exit

**Status: Done (user-accepted 2026-12-06; closed out; [note 620](../documentation/620-d36p-teleporters-and-level-exits.md)). Dependencies: D22F (exit mechanism, note 600), D36 audit (note 257).**
When Duke uses a level's teleporter / time machine at the end of a level, the
exit sequence switches to a third-person view (seen in D22F, for example
BLOOD BATHS' exit teleporter, object 9). In Modernized first person it should
stay in first person and feel spectacular. The game's own lighting during the
effect already helps; embellishment is expected, chosen after research.

Research: which levels end through a time machine or teleporter and which
other exits share the sequence; who owns the camera during the exit state
(`0x800c5684`, started by `0x80094a38`, about 4 s to the statistics screen,
note 600); what the first-person body and arms show there (start from notes
257, 305 and 306); references for a spectacular first-person teleport (light,
screen flash with `palfrom`, field of view, sound) with sources. Present a
short proposal before implementation, in line with the measured, simple
tuning first preference.

Acceptance: in Modernized first person every time-machine exit plays in first
person with the chosen embellishment, then reaches the statistics screen and
the correct next level as now; third person and Vanilla unchanged.

#### Work log

**2026-12-05 - research round 1: current state, exit code, references,
mockups (design artifact; no game code changed).**

- Captures (offscreen, private card copies, player files hash-checked; lab
  `recomp/analysis/d36p/capture.py`, local): BLOOD BATHS exit teleporter
  (object 9) and MINER 69ER room 50, first and third person, frame bursts
  from the walk-in to the statistics screen. First person stays effective
  through the whole exit (policy `active`, then `input-suspended`, blend
  1.0) until `world-change` at the statistics screen. Nothing of the beam
  shows from the eye: the effect is centered on Duke, the pistol and arms
  stay drawn after Duke is hidden, and the view holds still for the rest of
  the exit. In third person the game's white column and rings rise from the
  pad and Duke is gone by about +1 s.
- Exit code (L, from the EXE and the 25 level overlays): exit state
  `0x800c5684` is ticked by `0x80094730` (table `0x8001734c`). Call 3 (levels
  1-3, 6-8, 10-12, 27-29) sets state 6, then 7 with a 5000 ms timer (measured
  5.0 s; note 600's "about 4 s" is short), switches Duke to class 5
  (`0x80042f90`, normal update `0x800412a4` no longer runs, `+0x224 |= 0x40`
  blocks fire), clears camera `+0x80` bit 0 (stops following, still looks at
  Duke) and, when the object under Duke is type 179, starts the beam
  `0x80099614(player,1)`: sound `0x700a`, sparks, two blue type-24 glows, two
  ends separating to 1201 units in about 0.7 s, a white type-23 flash about
  600 units up, Duke's light `+0x1b` to 0xff, then hidden (flag `0x40`).
  Call 2 (levels 0, 5, 9) opens a portal (`0x800945ec`, looping hum `0x8001`,
  about 1 s ramp); when Duke touches it the beam starts and the camera look
  target `+0x4c` is pointed at the portal point. That fails the host pivot
  test (`modern_controls.cpp` `pivot()`), so first person is released
  (Orbit/Original): the portal exits are the ones that leave first person
  (from code reading; not yet captured). States 3-5 have no writer. The exit
  path has no palette or screen flash.
- References (sourced in the design artifact): Duke Nukem 3D
  (TRANSPORTERBEAM sprite and TELEPORTER sound, no full-screen flash; EDuke32
  `palfrom` as the Build-era screen tint), Quake and Doom teleport fog,
  Half-Life and Half-Life 2 (flash glimpses, never leaving the eyes),
  Titanfall 2 Effect and Cause, Dishonored Blink (FOV widening with the
  hands), Quantum Break (effects timed to the sound).
- Mockups (Photon, over real first-person captures, layered effect files kept
  local): pad light, beam walls, rings, FOV streaks, hands dissolve,
  white-out hold, next-level glimpse, statistics. Three options proposed:
  A inside the beam (also hide the floating weapon and keep the portal exits
  in first person), B adds the hands dissolve, C adds a glimpse of the next
  level during the white-out. Waiting for the user's choice of option,
  flash color and whether Duke keeps look control inside the beam.

**2026-12-05 - research round 2: every teleporter and exit
([note 620](../documentation/620-d36p-teleporters-and-level-exits.md));
scope widened to all teleports.**

- The user reported that ending a level always switches the view to third
  person in first-person play, that BLOOD BATHS' opening teleporters stay in
  first person, and asked for the challenge-stage teleporters and a full
  teleporter sweep, documented and in the artifact.
- Third-person switch reproduced (L): TIME TO KILL's portal exit reached by
  play (D22H objectives lab) releases first person (reason `orbit`) 0.1 s
  after the game points camera `+0x4c` at the portal (`0x800dd808`); OBEY OR
  DIE and PIG FACTORY share the code path (S). The beam-out exits tested
  (BLOOD BATHS pad 9, MINER 69ER room 50) stay in first person at 60 and at
  AUTO; any other level where the user saw the switch is still to be named
  and reproduced with the user's inputs.
- In-level teleport (L, BLOOD BATHS start-room pad 3): first person held, no
  beam visible, hard cut to the destination at about 0.9 s, then the fall.
- Sweep (L, all 27 playable level indices): 35 pads in 15 indices, all driven
  by level code as class 48 (type 179, True Grit's type 719): 3 portal exits,
  3 beam-out exits on pads, 6 challenge exits (any pad once enemies are dead),
  23 in-level (BLOOD BATHS 8 one-way with a retarget after three uses, MOLOCH
  4, arena 20 3, True Grit 8). Destinations and addresses in note 620.
- Artifact updated: today in all three cases (portal, beam-out, in-level),
  the teleporter atlas, the proposal applied per kind (exit, portal, in-level,
  pad-less exit). Still waiting for the user's choices. No game code changed.

**2026-12-06 - design rounds 3-5: design locked
([note 620](../documentation/620-d36p-teleporters-and-level-exits.md),
"Design").**

- Direction from the user's review: the teleport should feel like Duke 3D's
  (snappy, solid), one look for every teleport, pads that read as live, the
  level-end screen kept as its own job (D20L). The next-level glimpse
  (option C) was dropped: too slow for Duke and it would need per-level data,
  against the rule that the effect uses only what the game already signals.
- Research (L): Duke 3D's teleport from the EDuke32 source and `GAME.CON`
  (instant move, 0.4 s beam sprite at both ends, control kept, pad tile
  animated 4 x 67 ms). An EDuke32 capture under Xvfb froze in gameplay
  (menus run); not run on the user's display. TTK in-level teleport measured
  at 1.6 s with Duke locked (BLOOD BATHS pad 3: 0.8 s out, 0.8 s in). Every
  pad photographed: one disc model on most pads, a smaller disc at the bottom
  of PIG FACTORY's flooded pit, no model for True Grit's triggers; all static
  (no pulse, no light).
- Mockups (Photon over real captures): the short teleport at real speed, pad
  light states (dim, live, unlock), five pulse styles, four exit options.
- Locked by the user: the short Duke 3D-style teleport with control kept,
  pulse style B (Duke 3D shimmer), dim until usable, exit option 2 (flash,
  white hold, statistics fade up) until D20L, trigger framework (True Grit's
  flame teleporters later), the defaults for sound, arrival, lockout, third
  person, portals and enemy beam-ins, no menu option.
- No game code changed; implementation not started.

**2026-12-06 - implementation (Needs playtest).**

- Built as designed (note 620, "Implementation"): the beam runs fast for Duke
  (entry hooks `0x80099614`, `0x800996f4`; regenerated, codegen hash
  unchanged), a host-time teleport flash in the present tint, exit countdown cut
  to 330 ms with the white hold and the fade over the statistics screen (blank
  presents now ask the tint: framework patch exported and checked on the clean
  pin), portal exits held in first person, pads lit and shimmering while usable
  and dark while not (`teleport_pads.h`, `prop_lights.cpp`, `near_clip.cpp`).
- Lab (offscreen, private cards, player files hash-checked; scripts local in
  `recomp/analysis/d36p/`): BLOOD BATHS pad 3, Duke locked 0.27 s (was 1.6 s),
  flash gone 0.37 s after stepping on, first person throughout; BLOOD BATHS
  exit pad, statistics at 0.43 s (was 5.0 s), white fading over them until
  0.8 s, no black frame; TIME TO KILL portal by play, first person to the
  statistics (was an `orbit` release); third person shows the game's column
  through the flash; challenge 1 pad dark with enemies left and shimmering at
  0 (count set for the test). The first exit capture ran during an unrelated
  package install with heavy disk flushing (host contention, not the game);
  it was repeated once the disk settled.
- Limits: the disc itself does not dim on an unusable pad (Polymorph lights
  the static prop itself); the mockups' streak and sparks overlay are not drawn
  (the game's own sparks and glows show); Vanilla checked by code gating, not a
  run (the lab console is Modernized only).
- Checks: `unittest` (OK, 2 skipped), the CI runtime tests, `check_jobs.py`,
  `check_repo.py` all pass.

**2026-12-06 - owning the pad (deep dive; Needs playtest).**

- The user found the build right in function and asked to decode and own
  how the pad is drawn and lit, so it can be styled freely (note 620,
  "Owning the pad").
- Decoded (L): the pad model (41 vertices, 36 faces): 24 frame quads on two
  4-bit palettes, and the disc, a 12-triangle fan with face flag 2 (the
  draw context's constant color) on a 32x32 4-bit texture whose 16-color
  palette and art are the same in every level. The shader's added light
  (baked, lamps, dynamic) does not depend on the vertex color and the
  texels are near white: the disc's look is its palette, which is why the
  light byte, a model tone and the emitter mark (all tried) barely moved it.
- Built: our disc palettes in the second texture bank (y 482): four shimmer
  frames in Duke 3D's 67 ms rhythm and an off palette (dark smoked glass);
  an unlock flare (450 ms) when a pad turns usable in play; console `pad
  look ours|original` and `pad spin <degrees a second>` (UVs turned about
  the fan's center). Removed the tone and emitter attempts (no effect).
- Lab: challenge 1 off, unlock flare and shimmer; BLOOD BATHS and MOLOCH
  live; TIME TO KILL's shut portal pad off; spin and retail A/B.
- Levers documented and not used yet: the frame's palettes, a replacement
  model.

**2026-12-06 - one beat for the pad (Needs playtest).**

- The user saw the disc pulse faster than the metal frame, and the disc's
  rim not pulse. Cause: the frame pulsed through the light byte, written on
  the game thread, which reached the screen about one 67 ms step after the
  disc's palette (picked at the draw) and moved only the ambient part of
  the frame's light; the rim entries barely changed.
- A single-flash disc was tried first and read harsher; the user preferred
  the smooth option B shimmer, which stays.
- Now `teleport_pad_beat` (0, 0.26, 1, 0.42) drives it all at the draw: the
  disc's palette, its rim (toward the glow's cyan blue), the metal frame
  (its two gray palettes, the same in every level, swapped for ours at
  x 336-463, y 482, plus a small vertex color gain) and the light and glow.
  The light byte keeps the level's value while usable.
- Lab (`padrim.py`, challenge 1 unlocked, mean brightness): frame 53, 60,
  82, 66 (was 53 to 60, one step late); rim 56, 64, 83, 70; both peak on
  the disc's flash.

**2026-12-06 - the pad's look (Needs playtest).**

- The user found the pulsing frame not quite right and suggested a broader
  emission that spills onto the frame while only the disc pulses. Four
  looks were built as session console studies (`pad style frame|leak|halo|
  disc`) and compared in the artifact: real captures and a painted mockup.
- The pad's own dynamic light does not reach its frame (measured: 52-54
  through the beat with a strong low light, as with the disc alone), so the
  spill is drawn: a flat additive ring of light lying on the pad
  (`prop_pad_ring`, brightest at the disc's edge, fading across the bevel
  onto the floor), ordered over the pad's faces (`PropGlow::bias`), plus a
  graded vertex color lift near the edge and the wide halo.
- The user chose the leak with the wide halo; it is the default. Lab
  (`padstyle2.py`, one launch per look): challenge 1 and the TIME TO KILL
  portal pad (a copy of the user's slot 6 save) show the spill on the
  frame and floor on the flash.
- The user saw the ring draw over TIME TO KILL's crystal receptacles: it
  had been pushed 48 ordering slots nearer. It now takes the slot just
  nearer than the pad's nearest face (`PropGlow::on_prop`, as D56B's coin
  glows); the user confirmed the fix.

**2026-12-06 - closed out (Done).** User accepted. Checks: `unittest`
(OK, 2 skipped), the 9 CI runtime tests, `check_jobs.py`, `check_repo.py`;
the framework patch re-exported unchanged and applies to the clean pin.
Follow-up filed: D43A (the level title card held through a quick exit).

### D36Q - Level ends without a teleporter: transition

**Status: Done, user-accepted 2026-12-06 ([note 622](../documentation/622-d36q-level-end-kinds.md)). Dependencies: D36P (note 620, exit option 2).**

D36P gave every teleporter exit one short teleport and exit option 2 (flash,
short white hold, statistics). Several levels end without a pad, on a room
trigger (note 620, "Exits without a pad": DUKE HILL, MINER 69ER room 50,
GOLD AND GUNS, FAMILY JEWELS room 27, RESISTANCE IS FEUDAL, HOG HEAVEN, the
bosses). There the white fade has no teleport to motivate it and reads as
harsh. Duke 3D cut straight to the statistics on such exits; Doom melted the
screen. The user wants the options laid out in an artifact before choosing:
keep white, fade to black, a hard cut, or an original transition effect
(the idea of Doom's melt, not its effect), possibly per exit kind.

Test access (checked 2026-12-06, lab `recomp/analysis/d36q/`, private card
copy): `goto 6 room 27` and `goto 2 room 50` each put Duke in the exit room
and the level ends at once (white fade, statistics). FAMILY JEWELS has rooms
0-57; room 54 adjoins room 27. On MINER 69ER the level's title card is still
fading in over the white when arriving straight from `goto 2`. Wanted: a
walk-in spot before each exit, and a console command that sets MINER 69ER's
puzzle state (every gun disabled, the elevator running) so the real route
can be played to the end; it must follow the D60 rule for mission items.

Work: list every pad-less exit and how it ends (call 3, timing, fades); the
options artifact (stills or short captures per option, timings, Duke 3D and
Doom references); the user chooses; build it Modernized only, Vanilla
unchanged; before/after captures.

**2026-12-06 - dip to black built (Needs playtest).**

- The user chose option 2 from the options artifact: the dip to black
  (view to black over 350 ms, a 150 ms black beat, the statistics fade up
  over 300 ms). Teleporter exits keep D36P's white.
- The user also set a standard: the way a level ends must never be coded per
  level. Two kinds, as in Duke 3D (the nuke button, the end-of-level sector):
  a teleporter exit teleports out, an area exit dips to black, and the kind
  follows from how the level actually ends, so a level built later ends
  correctly. Recorded in note 622 and AGENTS.md; the owned framework for
  custom levels is filed as D36R (backlog).
- Build: `teleport_flash_exit()` (`screen_flash.cpp`) returns the kind when
  the exit state reaches 7: Teleport when Duke's departure beam started
  within 1.5 s and has not arrived (the game beams Duke only off a pad or
  through a portal), otherwise Area. `teleport_frame()` cuts the countdown
  to 330 ms (teleporter) or 500 ms (area). `level_end_dip_live()` gives the
  black tint, drawn by `present_tint` over the picture and the blank
  presents before the statistics; it is a fade, so SCREEN FLASHES does not
  reduce it. Modernized only (every path gated); Classic draws no tint.
- Lab (`recomp/analysis/d36q/`, private card copies, player files
  hash-checked): FAMILY JEWELS room 27 mean brightness 42, 26, 9, 0 over
  about 0.3 s, black, the statistics from about 0.8 s; MINER 69ER room 50
  black in about 0.3 s, the statistics at 0.62 s; BLOOD BATHS pad 9 keeps
  the white (213, 232, 250) into the statistics, unchanged.
- Not done: the other area exits (DUKE HILL, GOLD AND GUNS, RESISTANCE IS
  FEUDAL, HOG HEAVEN, the bosses) take the same path by construction but
  were not played to the end; the MINER 69ER puzzle-state command and the
  walk-in spots from the intake were not needed for this build and are left
  for D36R or a later test job.

**2026-12-06 - the time slip on every ending (Needs playtest).**

- The user playtested the dip to black at several exits (it worked), then
  chose option 5 from the artifact, the time slip, for every ending. The
  artifact gained a section previewing it across three real exits (FAMILY
  JEWELS, MINER 69ER, BLOOD BATHS' pad) with the teleporter either flaring
  first or slipping at once; the flare-first variant is built (the
  artifact's default), so the two kinds still read differently.
- Framework: a present band shear (`psx_mod_set_present_shear`,
  `gl_draw_present_shear` in `gpu_gl_renderer.c`, drawn before the tint):
  the fitted picture is copied and drawn back in bands moved sideways. The
  render-thread copies' name headers carry the two new symbols. Exported in
  the runtime patch; it applies to the clean pin.
- Title: `level_end_shear` and `level_end_live` (`screen_flash.cpp`) replace
  the dip and the white exit hold; 18 bands slide apart over 600 ms (eased,
  alternate directions, a seeded spread as in the mockup), blue at 0.35k and
  black at k^2 over them; a teleporter exit shows D36P's flare 120 ms first,
  fading as (1-k)^2. Countdown 830 ms (teleporter) or 700 ms (area). The
  unused white-exit code is removed.
- Lab: FAMILY JEWELS and MINER 69ER slip at once to black by about 0.55 s,
  the statistics from 0.8-1.0 s; BLOOD BATHS pad 9 flares, then slips; the
  same at AUTO frame rate (redraw presents).
- Not checked: the player's display at 180 Hz (timing is host time), the
  other exits played to the end, the portal exits.

**2026-12-06 - the picture holds during the slip.** The user saw the game
keep moving under the bands and asked for Doom's melt behavior: the picture
holds. The present shear gained a hold flag (framework): the frame the slip
starts on is copied once and the bands move that still. Lab: one copy for
36 sheared presents at 60 Hz and at AUTO; the patch re-exported and applies
to the clean pin.

**2026-12-06 - Duke's lines finish before the slip (live, then slip).**
The user heard a line cut on DUKE HILL's lever (UI slot 3, copied to
`research/savestates/d36q/`). Options went in the artifact (freeze, live,
black hold, over the statistics) with references (Doom lets sounds finish
under the melt; Portal 2's elevator fade waits on GLaDOS's lines; engines
gate scene changes on voice completion). The user chose live, then slip:
while Duke is mid-line at the exit (speech state `0x800c26a8` 5-7, DUKE TALK
on) the countdown is held and the level stays live; the wait ends when the
CD voice is quiet for 250 ms, the state ends, or 4 s pass. Lab on the
user's save: the whole line plays (words end 2.6 s after the exit), the slip
at about 3.0 s, the statistics 0.7 s later; before, the line was cut at
0.73 s. FAMILY JEWELS (no line) unchanged. Note 622.

**2026-12-06 - Duke keeps control while he finishes.** The user asked
whether Duke needs to be locked while the line plays, since the level ends
either way. At an area exit the game's lock (class 5, the camera's follow
bit) is now lifted for the wait and put back when the slip starts; teleporter
exits stay locked (beam). Lab on the user's lever save: Duke walked about 530
units during the line, re-locked at the slip, statistics on time; FAMILY
JEWELS (no line) unchanged.

**2026-12-06 - option 2: look and shoot, feet planted.** Full freedom let
the user jump out of DUKE HILL's lift during the line (and the exit's bit
`0x10000` keeps Duke immune, the original's damage gate). The user chose
option 2: movement inputs are held back while Duke finishes (`input_plant_feet`,
gameplay frame and pad word), looking and firing stay. Lab: W, S, A, Space
leave Duke in place; statistics on time. Look and fire are for the playtest
(the offscreen lab's mouse input does not turn Duke).

**2026-12-06 - sound: left silent for now.** The artifact compared what the
classics did (read from their source: Doom's melt and Quake's exit are
silent, Duke 3D's booms are on the bonus tally) and six of the game's own
sounds recorded in the lab (0x7009, 0x7005, 0x7001, the beam 0x700a, 0x3000,
0x000f; local clips in `recomp/analysis/d36q/clips/`). The user chose to
keep the slip silent until the sound test page (D19AI) exists; the slip's
sound is chosen there later. Teleporter exits keep the game's beam sound on
departure. Leading contender: 0x7005 (a short swept whoosh); 0x7009 is a
Duke death sound (identified by the user), ruled out.

**2026-12-06 - closed out (Done).** User accepted. Every level end plays the
time slip on a held picture (teleporter exits flare first, area exits slip
at once, the kind read from the game's exit, never per level); a line Duke
is still saying finishes first with the level live, Duke looking and
shooting with his feet planted; the slip stays silent until D19AI (leading
contender 0x7005). Checks: `unittest` (OK, 2 skipped), the CI runtime tests,
`check_jobs.py`, `check_repo.py`; the framework patch re-exported and applies
to the clean pin. Follow-ups filed: D36R (owned level-end framework), D61Y
(`goto end`, with `goto end open`).

### D36R - Own the level-end framework

**Status: Todo (backlog; user request 2026-12-06). Dependencies: D36Q (note
622), D20L (level-end screen).**

Today the level-end kind is read from the game's own exit (did Duke's beam
run): correct for every retail level, but owned by the game's code. For
custom levels the project needs its own exit triggers, as Duke 3D has them:
an object Duke uses (the nuke button; ours, a teleporter pad or button) and
an area Duke enters (an end-of-level sector; ours, a trigger room or
volume). Each trigger carries its kind and therefore its transition
(teleporter: D36P's flare, then the time slip; area: the time slip at
once), with D20L's level-end screen after either.

- Rule (note 622): the kind is never hard-coded per level; a level ends the
  way its trigger says.
- Scope when selected: map each retail exit onto the two trigger kinds,
  define how a custom level declares its exit triggers, keep the retail
  levels' behavior identical, Vanilla unchanged.
- Not started; filed so the standard is not lost while D20L reworks the
  ending sequence.

### D35I2 - A new wall climb animation at ladder pace

**Status: Done, user-accepted 2026-12-06 (note 232). Dependencies: D35I (wall
climbing, note 232), D36S (ladder pace, corner hand-off), D08K1 (animation
pipeline, note 184).**

D36S doubled the modern wall climb's step to match a ladder (about 700 units
a second); the wall's own strokes (199-205) keep their tempo, so in third
person Duke's hands slip along the frame. The user chose a universal fix over
a per-structure one: a newly authored wall climb used on every climbable wall
(the game's wall-family climbables: frames, scaffolds, panels), and on custom
levels later.

- Standard (user decision): a wall climb is one thing everywhere. The same
  pace, the same look and the same clips on every climbable wall, so a custom
  level's wall climbs like the game's own; no per-structure fixes.
- Start: a Blender session with Duke, the current wall strokes and the ladder
  strokes for reference (`ttk_anim.py blender-export`), and a design artifact
  (current reach and tempo, the target, the clips needed: up, down,
  sideways, rest, transitions).
- Build: author the strokes so reach per stroke times tempo gives ladder
  pace with the hands planted; pack them (`ttk-anim.pack`), play them from
  the modern wall climb as the crouch walk plays its clips; Vanilla and
  WALL MOTION original keep the native strokes.
- Test spots: RESISTANCE IS FEUDAL room 16 (`level 7; goto -2073 23053 29549
  330`), MINER 69ER room 40 (`NAME 2 -36885 5419 33917 358`), the D35I slot
  10 wall; first and third person.

**2026-12-06 - started: reference and design brief.** Clip timing from the
level 7 tables: ladder strokes 188/189 last 0.48 s of clip time (0.37 s in
play) and rise about 220-300; wall strokes 202/203 last 1.0 s and rise
about 280-320. Same reach, half the tempo: the new strokes keep the wall's
reach with the ladder's tempo. Reference scene (Duke's rig and mesh, wall
198-206, ladder 186-189, 207, 210, 155 as actions):
`research/d35i2/wallclimb-reference.blend`, worked headless. Design brief in
a private artifact (pace chart, pose strip, clips to build, open choices:
grip width, sideways pace, feel).

**2026-12-06 - choices and the first prototype.** The user chose a wide grip,
sideways at ladder pace and exactly the ladder's feel, and asked for very
high quality. Prototype (`research/d35i2/wc.py`, headless, previews in the
design artifact): the up cycle is the ladder's 188/189 (legs, body, rhythm
and reach unchanged; 299 + 219 rise a cycle) with the arms re-solved by
two-bone IK (`ttk_crouch_walk.Arm`) to grip about 220 out from the center
(the ladder about 90), elbows flared, hands keeping their angle. Plan: the
pose driven by distance climbed (one stroke per stroke-length, backwards for
down), a shimmy cycle for sideways driven the same way, diagonals blended;
then packing and runtime. Waits for the user's look at the prototype.

**2026-12-06 - prototype 2, the X frame.** The user found the legs too
narrow and asked for an X frame rather than a T, checked against the wall.
Measured: the game's wall strokes put the feet at about +-125-180 and the
hands at +-240-280, both much closer to the wall (hands about 60, feet about
45 in front of the pelvis) than the ladder (feet +-55, hands about 165, feet
140 out). Prototype 2 keeps the ladder's rhythm and reach with the wall's
geometry: feet about 140 out with the knees turned out (leg IK,
`ttk_crouch_walk.Leg`), hands about 230 out and 40 higher, at the wall's
depth. Previews against the game's wall climb in the design artifact.

**2026-12-06 - prototype 3, legs angled in.** The user asked for the legs to
push down at an inward angle like the original. Measured: the original's
knees sit about +-205-240 out with the feet at about 60% of that (+-90-180);
prototype 2's feet were as wide as the knees. Feet now about 95 out with the
knees flared (knees about +-125-235): the shin angles in through the whole
cycle. Previews updated.

**2026-12-06 - the up and down climb in game (Needs playtest).** The user
accepted prototype 3. Built: `ttk_wall_climb.py` (host clip 71, 32 keys by
distance, holding hand locked, released hand eased), `wall_climb_pose.inc`
(pose by distance climbed, written after the channel blend),
`wall_climb_dispatch` phase tracking; sideways back at the wall's own pace
until the shimmy exists. Lab: up 740, down 706 units/s, third person X frame
on the RESISTANCE IS FEUDAL frame, first person held. `unittest` OK. Next:
the shimmy (sideways at ladder pace), then the remaining test walls.

**2026-12-06 - shimmy and shooting (Needs playtest).** The user accepted the
up and down climb and reported two items. Shooting in third person while
climbing pointed the gun up: the pose wrote the gun arm the sidearm owns;
it now leaves ROT 13-15 to the game's aim while `climb_weapon_ready()`. The
shimmy is built (host clip 72, four beats, distance-driven, backwards for
left, eased against the climb by the last axis moved) at ladder pace. Lab:
sideways 630/530 units/s, first person held, firing shows the arm out toward
the shot. `unittest` OK (pack test now 24 clips). Not yet: the MINER 69ER and
slot 10 walls; the shimmy's look judged in game.

**2026-12-06 - shimmy examples.** The user confirmed the gun fix and found the
shimmy too clinical and punchy, with too-small movements. `ttk_wall_climb.py`
gained shimmy styles (step, beat windows, easing, pelvis sway with the chest
taking some back, head look, arcs): A today (240), B long reach (320, light
lean), C loose (300, overlapping beats, a slight overshoot and settle, sway,
bigger arcs), D swing (340, long hand reaches, legs catching up late, most
sway). All keep held limbs planted (under 0.5 units of drift). Animated at
ladder pace in the design artifact for the user to choose; the game keeps A
until then.

**2026-12-06 - shimmy D (swing) in game (Needs playtest).** The user chose D.
Built as the default style (340 steps). The lab then showed sideways steps
refused at some stopping points: the native query checks hand matrices and
the new pose can leave a hand reaching off the frame. The queries now run
with the hands at the wall rest's hold. Lab: right 624-645, left up to 686
units/s (stopping at the frame's corner), first person held. `unittest` OK.

**2026-12-06 - closed out (Done).** User accepted. One wall climb for every
climbable wall: up and down in the X frame at ladder pace (the ladder's
rhythm, a wide grip, knees out and shins in), the swing shimmy (D) sideways,
all driven by distance so the hands hold the frame; the gun arm left to the
aim while armed; queries from the rest hold. Checks: `unittest` (OK, 2
skipped), `check_jobs.py`, `check_repo.py`; framework patch unchanged.
Follow-up filed: D35I3 (climb straight from the catch).

### D35I3 - Climb straight from the catch

**Status: Done, user-accepted 2026-12-07 (note 623; the pole and chain climb
pace in D35I4). Dependencies: D35I2 (the new wall climb), D08J10 (ladder grab
and catch, note 562).**

Grabbing a ladder or a climbable wall has a noticeable pause before Duke can
climb: after a running jump catch he takes the weight and only after a long
wait does W start the climb. Wanted: the grab's thud stays, the wait after it
becomes a fraction, so the catch runs on into the climb when the climb key is
held, for every way onto them: a running jump, a standing jump, a grab from
the floor; ladders, poles and walls alike.

- Measure first: the catch clips (147, 148, 156, 210 on ladders; 147, 148,
  155 on walls) and the time from the grab to the first climb step today,
  per entry and per surface, in the lab.
- Design (user direction): keep the initial grab and its thud; it is the
  long wait after it, before the first climb step can start, that should
  shrink to a fraction of today's. The climb then starts from the hold (the
  pose blending into the D35I2 climb or the ladder climb); releasing W still
  settles into the hang.
- Keep: the D08J10 leg dangle below a high ladder bottom, D36S's corner
  hand-off, Vanilla unchanged.
- Start with its own design artifact (user request): flesh out exactly how
  the catch-to-climb should work, entry by entry and surface by surface,
  with measured timings, references and options to choose from, before any
  code.

**2026-12-06 - measured: walls wait, ladders already do not (design artifact, waits for the user's choice).**

- Lab: `recomp/analysis/d35i3/probe.py` (offscreen, empty cards, private
  settings copy; the player's files hash-checked by `atlas.Guard`), W held
  through the catch; per frame the lower clip, mode and height. Times are in
  fields (60 a second) from the catch to the first frame Duke has risen 40
  units in a climb clip.
- The thud is the same on both surfaces: 11-14 fields, about 230 units down
  as the hands take the weight.
- Ladders (LEVEL 0 alley): Modern 18 (running catch, 148 into 188), 10
  (standing, 147), 10 (W + E from the floor); Classic 54, 56, 66 through 156
  and 185. The D08J10 catch hand-over already gives ladders the short wait.
- Walls (Modernized): running catch 65 (level 7 room 16: 148, 155 for 35
  fields, 199), standing catch 70 (level 2 room 40: 147, 155, 199), W + E
  from the floor 74 (level 2: the mount 197, 199), corner catch 31 (148,
  207/210, the D36S hand-off), one level 2 running catch with no 155 32.
  With `DNTTK_WALL_MOTION=original` the level 7 run took 67: the catch and
  settle are original play, the wall climb starts only at 198-205.
- Poles and chains (LEVEL 0 street pole and room 31 chain type 612, from two
  save states the user made, loaded as private copies in the lab card
  folder): running catch 53-54 (148, 154 for 24 fields, 194), standing catch
  56 (147, 154, 194), W + E from the floor 90 (the mount 191, 192/194), the
  slowest entry on any surface. They have not had the D08J10 treatment.
  Side finding: the hang-climb steps 194/195 rise about 317 units in 30
  fields (about 630 units/s) against the ladder's about 800.
- Options in the artifact: A, the D08J10 recipe on walls (the catch until the
  thud bottoms out, then the D35I2 climb from the hold when W is held; 155 and
  197 hand over; target 15-20 fields); B, A plus a short still beat (about
  25-30 fields); C, playing 155/197 faster (ruled out, the D08J10 rule). Open
  questions: A or B, whether the wall and pole floor mounts keep their reach,
  and whether the pole and chain climb pace comes to ladder pace here, as a
  follow-up, or not at all.

**2026-12-06 - built: option A on walls, poles and chains (Needs playtest).**

- The user chose option A (the D08J10 recipe everywhere), floor mounts that
  step straight on like the ladder's, and ladder pace for every climb.
- `recomp/src/ttk/climb_catch.inc` (note 623): a wall catch hands over to the
  idle 198 once the swing bottoms out, and the D35I2 climb moves Duke from
  there; the idle's own one-update placement step (55-95 units here) is
  measured at 0x800411b8 and spread over 3 updates. A pole or chain catch
  starts 194 (192 without W), lifted to where the original climb starts (74
  below the catch height after 148, 117 above it after 147). The floor mounts
  197 and 191 convert on their first update, also at 0x800411b8.
- Lab, fields from the catch to the first climb step (before in brackets):
  wall running 18-20 (65), standing 10-11 (70), floor 6 (74), corner 18-19
  (31); pole and chain running 17-18 (53-54), standing 10-11 (56), floor 10
  (90). The thud is unchanged; first person stays effective throughout; W
  released at the catch rests; ladders unchanged (Modern 10-17, Classic 54).
- `ttk-controls-test`: new D35I3 group. The harness had not linked since D36P
  (two missing stubs, added) and two checks predated D36S (the wall step 14 at
  ladder pace; first person on a wall's 207-211); the D35I catch loop sets its
  clip each pass. 178 groups pass; 330 Python tests pass.
- Pole and chain pace not changed: their hang-climb 194/195 runs about 640
  units/s against the ladder's about 740 (16% slower). Raising it means either
  playing 194/195 faster or authoring a distance-driven pole climb as D35I2
  did for walls; the first conflicts with the no-sped-up-clip rule. Waits for
  the user's decision.
- Limits: offscreen only; third-person wall frames were not reviewable in the
  lab (camera occluded), walls checked in first person and by placement.

### D35I4 - Pole and chain climb at ladder pace

**Status: Done, user-accepted 2026-12-07 (note 624). Dependencies: D35I3,
D35I2 (the authored wall climb, note 232).**

Poles and chains climb with the original hang-climb 194/195 at about 640
units a second; ladders (188/189) at about 740. The user chose an authored
climb rather than playing 194/195 faster (the no-sped-up-clip rule): built as
D35I2 built the wall climb, the ladder's two strokes posed onto the pole by
inverse kinematics, sampled by distance climbed so the holding hand stays on
the pole at any pace and climbing down plays the cycle backwards. Candidates
first, in the design artifact; the user picks one, then it goes in game (a
host clip in `ttk-anim.pack` and a pose writer as `wall_climb_pose.inc`, with
the pole pace driven by distance).

**2026-12-06 - three styles rendered (waits for the user's pick).**

- `recomp/tools/local/ttk_pole_climb.py`: styles A grip (hand over hand, the
  feet pinching the pole in front and stepping up in turn), B frog (knees
  wide, soles on the pole's sides, elbows out) and C rope (one leg hooked round
  the pole; the feet clamp while the legs straighten, then draw up together
  while the hands hold). Pole axis 225 ahead of the pelvis as the original
  places Duke; hands on the pole, ankles 95 short of the axis so the toes
  stop at its front (the first render had them through it). Holding-hand slip
  1.3-1.5 units over a cycle; cycle 518 units, 32 keys.
- `ttk_anim.render` takes optional flat scene triangles (`extra`), drawn in
  the depth buffer, for the pole.
- Behind (play view), side and front-quarter GIFs of each style at 740 units/s
  and of today's 194/195 at 640, in the D35I3 design artifact (renders local
  under `research/d35i4/`).

**2026-12-06 - style A in game (Needs playtest).**

- The user chose style A (grip). `ttk_pole_climb.py` builds it as host clip
  73 in `ttk-anim.pack`; `src/ttk/pole_climb_pose.inc` (note 624) writes it at
  0x800411b8 by a phase that follows the distance climbed, and adds
  740/640 - 1 of the original's height change each update so the climb runs
  at ladder pace. The original handler still owns strokes, sounds, the top
  exit, the step-off and letting go. Developer: `DNTTK_POLE_CLIMB=original`,
  `DNTTK_POLE_PACE`.
- Lab: chain about 735 units/s, pole from the floor about 730, down about
  726 (was about 640; ladder 740). Up, stop, down and the bottom step-off on
  both. Third-person frames show the grip on the pole; first person shows the
  hands taking the pole much as the original arms did.
- `ttk-controls-test` passes (pace, phase, placement, CLASSIC, pose easing);
  `test_ttk_anim` counts 25 pack clips; 330 Python tests.
- Found: the original step-off at a pole's bottom (191) takes about 1.5 s
  before Duke walks; outside this job.

**2026-12-07 - closed out.** User accepted after a playtest at the pole and
chain spots (LEVEL 0, `goto 0 at 60 -9721 7378 179` and
`goto 0 at 70556 519 54610 355`). D35I3 closed with it. Before/after GIFs of
the pole climb kept locally in `research/before-after/D35I4/`.

### D35I5 - Step off a pole, chain or ladder without the wait

**Status: Done, user-accepted 2026-12-08 (note 627). Dependencies: D35I3 (climb from the catch, note 623), D35I4 (pole and
chain climb, note 624), D08J10 (ladder grab, note 562).**

Getting onto a climb now flows (D35I3) and the climb itself runs at ladder
pace (D35I2, D35I4), but getting off still drags. Found during D35I4: at the
bottom of a pole or chain the original step-off 191 takes about 90 fields
(1.5 s) before Duke walks again (note 624, Limits). The user also noticed
the slowdown leaving ladders. Wanted: leaving a climb as quick as getting on,
the D35I3 recipe applied to the way off.

- Measure first, in the lab, per surface and per way off: the pole and chain
  bottom step-off (191), letting go, and the top exit (196); the ladder's
  bottom step-off (a 185 after mode 3, left to the original by D08J10), its
  top exit and letting go; walls (D35I2) for comparison. Time from the exit
  input (or reaching the bottom) to Duke walking under control.
- Design (with its own design artifact, as D35I3): keep the step-off's
  landing weight, cut the wait after it to a fraction, hand control back as
  soon as the feet are down; movement input held through the exit should
  carry straight into walking (no sliding, no sped-up clips: re-route or
  author, D08J10 rule).
- Test spots: the LEVEL 0 pole and chain (`goto 0 at 60 -9721 7378 179`,
  `goto 0 at 70556 519 54610 355`) and the LEVEL 0 alley ladder (note 562).
- Keep: Modernized with LADDER CLIMBING MODERN only; CLASSIC and Vanilla
  unchanged; first person through every exit (D36S); D35I3 catches and the
  D35I4 pose untouched.

**2026-12-08 - measured: the way off waits up to 1.7 s (design artifact, waits for the user's choice).**

- Lab: `recomp/analysis/d35i5/exit.py` (offscreen, empty cards, private
  settings copy; the player's files hash-checked by `atlas.Guard`), per frame
  the lower clip, mode and position, Modernized with LADDER CLIMBING MODERN
  (the exits are the original's in every mode). Fields at 60 a second from
  the first frame of the exit clip to Duke walking or standing under control.
- Bottom step-offs, S held: pole 191 89 (feet down at about 46, then about
  43 standing up with the hands still out), chain 191 90 (46 + 44), wall
  197 74 (46 + 28; LEVEL 2 room 40), ladder 185 64 (a slow climb down,
  272 units in about 54 fields, about 300 units/s against the climb's 740).
  All three are the floor mounts played backward.
- Top exits, W held: ladder 190 100 (LEVEL 0 room 68 sewer) and wall 206 100
  (LEVEL 2), one shared clip: keys 0-4 about 48 fields of still hang, the
  pull-up about 24, the stand-up about 28. Pole and chain 196 timed from the
  clip only (400 ticks, about 73: a 27-field hang); the lab pole and chain end
  at a rest under a ceiling, so a save state at a pole or chain top onto a
  floor is needed to measure it live.
- Letting go (Space mid-climb, about 700 up): fall 108 32-35 fields, then the
  shared landing 105 holds 36 with no input and hands over at 18 with a
  direction held. Proposed unchanged (the game's landing for every drop).
- Getting on today, for comparison: 10-18 fields (D35I3).
- Side-view keyframe strips of 185, 190, 191, 196 and 197
  (`recomp/analysis/d35i5/sheet.py`, renders local under `research/d35i5/`).
- Options in the D35I5 design artifact: bottom A (feet down, then walk:
  pole, chain, wall to about 46, ladder about 54), B (the climb carries Duke
  down at climbing pace, the step-off entered at its drop and handed over at
  the feet: about 18-25 everywhere), C (an authored step-off, about 20); top
  A (no still hang: about 52 and 46), B (A plus a hand-over to the walk once
  the feet are on top: about 30 and 28), C (an authored pull-over). B and B
  recommended. Waits for the user's choice.

**2026-12-08 - built: option B at the bottom and the top (Needs playtest).**

- The user chose B for both. `recomp/src/ttk/climb_exit.inc` (note 627): an
  exit clip (191, 185, 197 backward after a climb; 190, 206, 196) is entered
  at its first key with weight on its second update, every body channel
  jumping there while still blending from the climb pose; the root motion of
  the skipped keys is given over the kept key (the first key's measured rate,
  the skipped roots, and for a backward clip the difference to the motion the
  game takes from the climb's previous frame). When the feet are down or on
  the top Duke is handed to the floor as the original's end of the clip does
  (mode 0, idle 63), with the height still to come at once; the top's step
  onto the floor eased over 4 updates, the bottom's stand-up step left out.
- Read from the code: mode-8 root motion is per frame (forward the current
  frame's root, backward minus the previous frame's, turned by the yaw), the
  first frame carries the pelvis change from the clip before; a backward
  185/191 ends at 0x8004cb68.
- Lab, fields to control (before): pole bottom 24 (89), chain 25 (90),
  ladder bottom 29 (64), wall bottom 30 (74), ladder top 30 (100), wall top
  30 (100); end heights within 5 of the original's (the wall bottom 41 under
  it, taken up by the floor in 3 updates); S or W held walks on 2-6 fields
  after the hand-over; first person stays effective; letting go unchanged
  (70); CLASSIC unchanged (90, 64, 100, 101). Third-person frames reviewed.
- `ttk-controls-test`: new D35I5 group; the harness link was repaired (the
  `input_take_cheat` stub predated D26N's signature). 181 groups pass; 335
  Python tests pass.
- Limits: offscreen only; the pole and chain top exit 196 not reproduced live
  (needs a spot whose top leads onto a floor); walls measured at LEVEL 2.

**2026-12-08 - closed out.** User accepted after a playtest of the climbs.
Before/after frames kept locally in `research/before-after/D35I5/`. The pole
and chain top exit 196 remains unreproduced live.

### D35I6 - Wall climb legs looking down (MINER 69ER room 40)

**Status: Done (user-accepted 2026-12-09). Dependencies: D35I2 (the new wall climb), D36J5 (first-person legs, hip clearance).**

On MINER 69ER (level index 2, `goto 2 at -36773 5597 34636 face 5`;
landmark line `NAME 2 -36773 5597 34636 5`), room 40: on the climbing wall,
looking down in first person shows Duke's legs disembodied, the defect
D36J5 revision 5 fixed for ladders long ago. The user reported that the
medieval climbing walls do not show it, and wants the legs presented as
well as they are in Duke's other costumes and on other climbs.

Research (2026-12-09, code and notes only; nothing run yet):

- Level index 2 is MINER 69ER, Old West (note 628), so Duke wears the
  cowboy costume here. Notes 623 and 627 call this wall a medieval one;
  that label is wrong (the D35I3 and D35I5 timings were measured on this
  wall, in the cowboy costume, without a look at the legs).
- `recomp/src/ttk/first_person.inc`: the wall owns the first-person view
  (`first_person_wall`, the climbed object's flags `(flags&0x700)==0x100`,
  mode 3, animations 147, 148, 155 and 197-211). Climbing owners always
  draw the legs; `first_person_legs_matrix` gives every owner 48 units of
  setback, ledge hangs 88 more (D36H9), and only the ladder owner and
  surface swimming the computed hip clearance (`leg_hip_clearance`, D36J5
  r5, D14G1). The wall owner gets no hip clearance, and the climb eye sits
  over Duke's root with no setback.
- Nothing in that path depends on the costume; the cowboy model orders its
  joints differently and has its own leg meshes, checked by unit tests
  only, never visually while looking down.

Hypotheses, most likely first, with the measurement that settles each:

1. The cowboy legs rise higher above the hips and walls have no clearance:
   compare `leg_hip_l` and `leg_hip_clearance` (present trace) looking down
   here against a RESISTANCE IS FEUDAL wall (level 7) in the medieval
   costume.
2. This wall runs another clip family: note 623 records the level 2 catch
   without the 155 grab. A ladder-family hang (207-211) leaves the D35I2
   pose and swings the hips forward, the D36J5 r5 case without its
   clearance: log `player+0x60` and `DNTTK_WALL_TRACE=1` while looking down.
3. The wall's geometry holds the root nearer the panel than on level 7, so
   the hips come into view: compare root-to-wall distance and hip position
   relative to the eye at both walls.
4. Another owner takes over (flags not exactly 0x100, an animation outside
   the ranges): log the climbed object's flags and the first-person owner.

Likely direction: give the wall owner the hip clearance the ladder owner
has (`first_person_legs_matrix`), with the margin the costume needs, as
D14G1 did for swimming; verify in every costume (modern, cowboy, medieval,
and the rest) on walls, ladders and hangs, never only this spot. Modernized
only; Vanilla unchanged. Acceptance: looking down on this wall and on
every other climbing wall, the legs present as on ladders (no open hip
tops, no floating legs), in every costume; give the user a `goto` line.

**2026-12-09 - built: the wall gets the ladder's hip clearance (Needs playtest).**
Measured first (offscreen, empty cards, private settings copy; lab
`recomp/analysis/d35i6/look.py`, kept local): on the MINER 69ER wall
(cowboy) at the 60-degree look limit both thighs' open tops sat at the
bottom of the picture, knees drawn up beside the eye with the boots
between. Hypothesis 1 holds, and it is not costume-specific: the
RESISTANCE IS FEUDAL wall (medieval, `goto 7 at -2300 23053 29300 330`)
shows its leg the same way, smaller and darker. The owner is `wall`
throughout (clips 197-203, modes 3 and 8); no other owner takes over.

Change (`first_person_legs_matrix`, `recomp/src/ttk/first_person.inc`):
the wall owner joins the ladder and surface swimming in the computed hip
clearance (`leg_hip_clearance`, the setback still capped at 192). The
ladder margin (48) barely moved the legs, because the wall pose raises the
thighs' mesh well above the hip joints; a margin sweep (48, 120, 160, 240)
through idle, climbing up, climbing down and the mount clip at full look
down: 160 still left the medieval leg in view, 240 (the surface-swim
margin) cleared both costumes in every captured frame. At level and mid
pitch nothing changes (the clearance is zero there). Developer tuning only:
`DNTTK_FP_WALL_LEG_MARGIN`. Ladders keep their own margin (ladder look-down
compared before/after: unchanged). Modernized first person only; Vanilla
has no first-person legs and is unchanged.

Result in play: looking down on a climbing wall, the legs slide back out of
the picture instead of showing open thigh tops; they are not drawn going
down the wall as on a ladder, because the wall pose holds the knees up next
to the eye. Tests: `unittest discover -s recomp/tests/local` 336 OK
(2 skipped). Remaining: the user's look on the real display, in both
costumes; poles (the D35 pole presentation, legs wrapped round the pole)
were left as they are.

**2026-12-09 - revised: the knees, a sliver in view (Needs playtest).**
On review the user asked for the legs a touch further forward, a little in
view. A hip margin cannot do that evenly: at 100 the cowboy showed a knee
tip while the medieval leg came back in full (that costume's thigh mesh
rises much higher above its hips). The wall now clears the knee joints
(parts 2 and 6) as well as the hips; measured that way both costumes agree:
0 keeps the knees just out of the picture at the look limit, -40 shows the
knee tops, and the default -20 a thin sliver at the bottom edge through
the strokes on both walls. Ladders and swimming keep the hip-only
clearance.

**2026-12-09 - revised: planted feet (Needs playtest).** On review the user
liked the knee sliver but found Duke's feet not touching the wall, and
suggested angling the legs in. Measured with a temporary joint trace on
both walls: the wall climb plants the toes and hands at the panel (toes
about 45 in front of the pelvis), and the D36J5 rigid setback (the whole
rig moved back along the view, 48 plus the clearance) carried the feet
110-190 units off it. Joint matrices proved row-vector (world = M^T local
+ T: the knee is the thigh's constant local (0.6, 224, 37), spread under 1
unit through the climb).

The wall's legs are now a two-bone chain in the draw: ankle and toe joints
keep their native matrices (the feet stay where the pose plants them), the
hip roots move back by the setback, each knee is re-solved on its own leg's
bend plane with the native lengths, thigh and shin take the smallest
rotation onto their solved bones, and the thigh accessory (part 21) rides
the right thigh. The setback is the smallest in [48, 192] (and within the
legs' reach) that puts hips and solved knees the margin (-20) below the
picture. Developer A/B: `DNTTK_FP_WALL_LEGS=rigid`.

Evidence (offscreen lab, `recomp/analysis/d35i6/look.py`, kept local): both
walls at the look limit through rest, climb up, climb down and the shimmy
both ways show the boots at the wall face (cowboy) and on the scaffold bar
(medieval), shins running out of view, the knee sliver kept. Solve
statistics over 1,075 draws: thigh and shin lengths kept within 1 unit,
knee bend direction kept (cosine 0.92-1.00), knee angles 57-173 degrees;
every wall clip seen (197-203) solved, none fell back. Presentation
smoothness (view space, present order): the solved knee moves as evenly
across game-frame boundaries as within them (median 14.4 vs 14.5 units per
frame), like the native ankle. Ladder look-down unchanged. Remaining: the
user's look on the real display; the wall's corner clips (207-211) keep
the rigid fallback if they ever fail to solve (not reached in the lab).

**2026-12-09 - User accepted.** The planted-feet build is accepted on both
walls. The user then reported the arms in the drop off the wall; that is
filed as [D35I7](#d35i7---empty-arms-in-the-fall-off-a-wall).

**2026-12-09 - Done.** Closed out with D35I7. Before/after captures (local):
`research/before-after/d35i6/`.

### D35I7 - Empty arms in the fall off a wall

**Status: Done (user-accepted 2026-12-09). Dependencies: D35I6 (the wall climb legs), D36H6 (empty-hand framing).**

Climb a little way up a wall in first person (MINER 69ER room 40,
`goto 2 at -36773 5597 34636 face 5`), press Space to drop and look down:
the arms show without a body and their shoulder ends are in view. In the
cowboy costume the sleeves are open tubes at the top; the medieval arms
have closed shoulder pieces, so the same framing looks normal there.

Done when the fall off a wall keeps the shoulders out of the picture at any
pitch in every costume, hands still in view where they were, with walking,
jumping and armed views unchanged and Vanilla untouched.

**2026-12-09 - shoulder clearance (Needs playtest).** Measured offscreen
with a temporary joint trace (removed): after the drop the owner is the
unowned fall (clip 108), the weapon is holstered, and the empty arms take
the D36H6 path (native pose lowered 120 along the view's down axis; the
torso stays hidden). The eye sits only about 120 above the shoulder joints
there (standing, about 190), so looking down the upper arms and sleeves
reach the bottom of the picture: at the look limit the shoulder joints
were only 60-90 units below its bottom edge, while the sleeve mesh rises
well above the joint.

The empty-arm lowering now adds a shoulder clearance like the legs' hip
clearance: the extra screen-down shift that keeps both shoulder joints
(parts 10 and 13) 160 units below the bottom of the H=256 picture. A move
along the view's down axis adds exactly its length to the view height and
leaves depth unchanged, so the need is direct; it is 0 whenever the
shoulders are already clear (ordinary walking and looking keep about 245),
continuous in pitch and pose, and computed from the native matrices and the
draw camera (identical in replay). Applies to the Ground, Committed and
Fall owners' empty arms; armed views, contact arms and Vanilla are
untouched. Developer tuning: `DNTTK_FP_ARM_SHOULDER_MARGIN=<units>`.

Evidence (offscreen lab, kept local): on the cowboy wall at the look limit
the red sleeves no longer reach the bottom corners and only forearms and
gloves show at the edge; the medieval wall the same, its arm lower in view.
An armed jump is unchanged. Remaining: the user's look on the real
display; unarmed jumps share the rule (same eye, same open sleeves) and
were not separately captured.

**2026-12-09 - Done.** User accepted. Before/after captures (local):
`research/before-after/d35i7/`.

### D36S - First person drops to third person when a climb hits a corner

**Status: Done, user-accepted 2026-12-06 (note 232). Dependencies: D36H5
(first-person arm coverage).**

Priority high. On RESISTANCE IS FEUDAL (level 7) room 16 at -2073 23053
29549, facing 345 (landmark line `NAME 7 -2073 23053 29549 345`): climbing
the structure there works, but if Duke hits its corner during the start of
the climb, the view drops from first person to third person.

Research first, before any change:

- Reproduce at the landmark with the player's real input (run into the
  climb so the start of it catches the corner) and log the first-person
  state each frame (`ttk_input` fp reason, effective, action) and Duke's
  class and animation through the drop.
- Identify which release path fires (the release reason) and which climb or
  collision state the corner hit produces that first person does not cover.
- Classify: one structure's geometry or a game-wide climb state (fix the
  system, not the level). Read the D36 audit (note 257) and the D36H5 notes
  (305, 306) first.
- Report the cause and a proposed fix for the user to choose; no code until
  selected.

**2026-12-06 - research: cause found (fix proposed, waits for the user's choice).**

- The user's session log (2026-12-06, the landmark's `goto here` line) shows
  the structure is a climbable wall (object `0x801d58fc`, type 882, type flags
  `& 0x700 == 0x100`), not a plain ladder. The failing climbs went: catch 147
  or 148, then 210 (climb transfer) and 207 (bottom hang), then the view
  dropped; the second time Duke hung at 207 and third person stayed until the
  user's `goto`.
- Reproduced in the lab (`recomp/analysis/d36s/`, private card copy, player
  files hash-checked): from the landmark facing 330, W + Space, then W + E:
  catch 148 at the wall's corner, 210, 207, first person released with reason
  `traversal` (not capable) and held in third person while Duke hangs; the
  same climb from straight in front (facing 0, or from the user's earlier
  spot) gives 148, 155, 199-203 and stays in first person.
- Cause: `first_person_wall()` (`first_person.inc`) owns wall catches 147/148,
  transfer 155 and 197-206, but not 207/210/211. Those are the ladder
  family's bottom hang and climb transfer (D35E, note 227), owned only by
  `first_person_ladder()` for plain ladders. A corner catch on a wall plays
  them, nothing claims the presentation, and the eye falls back to the orbit.
  Game-wide: any climbable wall caught this way, not this structure only.
- Proposed fix: add 207, 210 and 211 to the wall's attached clips (same
  object gate), check the 108 at 9/3 drop handoff from them, and run the
  D35I wall lifecycle checks plus this corner route (first and third person,
  60 and 180 Hz).

**2026-12-06 - fixed (Needs playtest).** The user reproduced it again from
`level 7; goto -2073 23053 29549 330` and recorded it
(`research/screencaps/Video_2026-12-06_19-26-56.mp4`): Duke climbs the frame
in third person after the corner catch; that session's log adds 211 and 208
after 207, and the drop's 108 at 9/3 refused as unsupported-camera.
`first_person_wall()` now owns 197-211 (was 197-206), so the corner catch and
its hang, moves and drop stay in first person; the object gate is unchanged
(walls only). Lab: the corner catch (148, 210, 207), a drop and the landing
stay first person (`wall`, then `fall`, then `ground`) at 60 Hz and AUTO;
the straight climb (148, 155, 199-203) unchanged. `unittest` OK. Not seen in
the lab: 208, 209 and 211 on this wall (covered by the range); the player's
180 Hz display.

**2026-12-06 - the corner hang climbs (Needs playtest).** The user reported
the climb felt slow and off. Measured on this frame (lab, 3 s of W): modern
wall climb 353 units/s, the original's (`DNTTK_WALL_MOTION=original`) 301,
but after a corner catch Duke stayed in the ladder family's hang 207 and
barely moved (74 units, then none): the modern wall climb only drives the
wall's clips 198-205 and a wall has no ladder climb to hand off to.
`wall_climb_dispatch` now hands a wall's corner hang (207, 208, 209, 211,
after the 210 transfer) to the wall idle 198, so the wall climb owns it
(`wall_corner_handoffs`, `DNTTK_WALL_TRACE` logs each). Lab: the corner catch
then climbs at 364 units/s with the wall strokes 199-203, first person held;
third person shows the catch, then normal strokes, no visible snap. Climb
speed itself is a separate question (the no-sped-up-animations rule).

**2026-12-06 - ladder pace on walls (Needs playtest).** The user asked for
wall climbing to match a normal ladder climb (it felt like the old slow ladder
start fixed in D08J10). Ladder steps 188/189 climb about 700 units a second
(note 562); the modern wall climb gave about 350. `wall_climb_dispatch` now
uses twice the native step (`DNTTK_WALL_PACE` developer override), strokes at
their native tempo, and a refused step retries at half size. Lab: 650-720
units/s straight and after a corner catch, first person held; the full climb
reaches the top and steps off (206); third person reads as a normal climb.
`unittest` OK. Note 232 (D36S follow-up), the manual.

**2026-12-06 - closed out (Done).** User accepted, with D35I2: first person
holds through a wall's corner catch, and the corner hang hands over to the
wall climb.

### D36T - Legs show looking down while throwing a pipe bomb

**Status: Done (user-accepted 2026-12-10). Dependencies: D36J5 (first-person legs, hip clearance).**

Reported 2026-12-10: in first person, looking straight down and throwing a
pipe bomb shows Duke's legs disembodied. Spot: HOG HEAVEN (level index 10,
Ancient Rome costume), room 19, `goto 10 at -18605 -2563 -59696 face 180`
(landmark line `NAME 10 -18605 -2563 -59696 180`).

Done when a throw at the look limit keeps the legs as they look standing
still there (no open thigh tops), with walking, running, crouching, jumps,
kicks, ladders, walls and swimming unchanged and Vanilla untouched.

**2026-12-10 - ground hip clearance (Needs playtest).** Reproduced offscreen
(lab `recomp/analysis/d36t/throw.py`, kept local; empty cards, private
settings copy): at the reported spot, pitch at the 60-degree limit, the throw
brings both white thighs up into the lower third of the picture with their
open tops facing the eye. The owner stays `ground` (animation 63) through the
throw; the throw swings the hips forward and up (a temporary trace of the hip
joints against the eye: standing about 8 behind and 343 below, the throw up
to 47 in front and 307 below), and the ground owner had only D36J5's fixed
48-unit setback. Ladders, surface swimming and walls already took the
computed hip clearance (`leg_hip_clearance`, D36J5 r5, D14G1, D35I6).

Change (`first_person_legs_matrix`, `recomp/src/ttk/first_person.inc`): the
ground owners (Ground, Committed, Fall) take the computed clearance too, with
an 85-unit margin, the hips' own clearance standing still at the look limit
(about 88), so a lunge never lifts the legs above the standing framing. The
setback stays within D36J5's cap (192); at level and mid pitch, standing,
jumping and kicking the clearance is 0. Measured margins on the throw: 48
left the thigh tops in view, 64 most of them, 85 held the standing framing
through every captured frame (30 consecutive samples). Developer tuning only:
`DNTTK_FP_GROUND_LEG_MARGIN=<units>` (`off`: the old rule). Modernized first
person only; Vanilla has no first-person legs.

Costumes: the same throw on MINER 69ER (cowboy, `goto 2 at -36864 6000
33000 0`) and RESISTANCE IS FEUDAL (medieval, `goto 7 at -2300 23053 28500
330`), with and without the change: the old rule lifts the jeans well into
view mid-throw, the new one keeps them a low sliver; the medieval legs show
the same, darker. Tests: `unittest discover -s recomp/tests/local` 345 OK (2 skipped). Before and
after captures (local): `research/before-after/d36t/`.

Side effect to judge in play: walking, backing up and strafing at the look
limit also lift the hips above the standing framing on some strides; those
strides now slide the legs back by the same rule (up to the cap), so the
stride legs stay at the bottom of the picture rather than climbing it.

**2026-12-10 - Done.** User accepted. Before/after captures (local):
`research/before-after/d36t/`.

### D36U - Hand glitches switching to the Shotgun

**Status: Done (user-accepted 2026-12-11). Dependencies: D63 (weapon switch), D36N (Shotgun support grip).**

Reported 2026-12-10: in first person, switching from the pistol (2) to the
Shotgun (3), and also from 4 and from 1 to 3, shows for a frame or two a lone
right hand as the switch passes, then artifacts around the left hand, which
extends outward away from the weapon for a frame or two. Intermittent.

Done when switches into the Shotgun (from every slot that reaches it) show the
support hand on the weapon or out of view in every redraw, never stretched
away from it, checked by a repeatable lab over many switches; the Shotgun's
ready grip, pump and the other two-handed weapons unchanged; Vanilla and
CLASSIC switching untouched.

**2026-12-10 - support hand held through the switch (Needs playtest).**
Lab `recomp/analysis/d36u/` (kept local; private D49 card copy, offscreen
180 Hz, `DNTTK_PRESENT_TRACE` per redraw, with new lab traces of the support
chain's slot, clip, key and hold and of hidden arm parts). Cause, measured:
the Shotgun's draw and put-away clip (21; 22 its variant) is the original
third-person draw, whose left hand hangs at Duke's side. D36N holds the
support chain on its ready grip (clip 20 key 0) only on the ready, fire and
pump clips, fading in over 60 ms once clip 20 starts. Through the switch's
rise the support wrist sat 510-640 units from the right hand (ready hold
338): out of view at first (the lone right hand), then swinging in, stretched
away from the gun, until the hold had faded in a tick after clip 20 began.
Timing against the rise varies with the frame, hence intermittent. The other
two-handed weapons were measured too (pistol to Gatling, Energy Weapon,
Flamethrower, Buffalo Rifle): within a few units of their ready hold
throughout; the RPG hides its arms by design (D63A).

Change: in a modern switch (WEAPON SWITCH MODERN, eye view) the Shotgun's
hold is full on clips 21 and 22 (`viewmodel_motion.inc` `shotgun_update`,
and the draw itself in `first_person.inc`, since the published hold blends in
a tick late). The switch's drop and rise already carry the whole gun and
both arms about the grip. A/B: `DNTTK_FP_SWITCH_GRIP=0`. Results: 18
switches into the Shotgun (from 2, 4 and 1, six each) keep the support wrist
at 337-359 units throughout, never hidden; putting the Shotgun away (to 2 and
to 4, four each) 337-353. Matched captures:
`research/before-after/D36U/` (local; before: the left fist below the risen
Shotgun). Python tests 345 OK; check_jobs and check_repo OK. The native
controls harness still stops at its argument check (predates the job, noted
under D63C). Remaining: the user's playtest on the real display.

**2026-12-11 - round 2: the right hand and the empty hands.** After the
playtest the left hand was fixed, but the right hand still flashed on
switches among 2, 3 and 4, and putting a weapon away with 1 showed odd bits.
The lab grew a per-tick film (`d36ulab.py film`: 60 Hz offscreen, repeated
presses, frames filed by game tick) and a trace of the native empty-hand
draws. Measured: the right display arm follows the gun smoothly (at most 3.4
units a redraw), so the skeleton was not at fault. Between a drop and the next
draw the hands are empty (equipment 0) for about 100 ms at the D63 4x, and
the game draws Duke's native unarmed arms there; the right glove reaches over
the shoulder for the next gun 38-110 units from the eye, across the middle of
the view, a dark slab for a tick in every switch through empty hands (2-3,
3-2, 2-4, 4-2, 4-3 from 1, and the reverse; with WEAPON SWITCH CLASSIC too).
After a put-away to empty hands (key 1 from a gun) the hands come forward from
behind the eye (z -52 to 45) into their rest pose, crossing the near plane.

Change (`switch_motion.inc`, `first_person.inc`): in a modern switch the
native empty hands are hidden at the eye from the drop until the next draw, and
after a put-away until the arm channel settles (its previous and current
frames equal for three updates, at most 700 ms); a draw from empty hands
(request pending) hides them too. Only drops the player asked for (the D63
request test, no E stow or traversal); throws keep their native hands. The
flag travels with the frame (`RenderState::fp_switch[9]`), since the redraws
run behind the live update. While hidden between a drop and the next draw the
published pose is the rise's start, not the drop's end, so the new gun's first
tick (put in hand after this layer steps) is not drawn in the dropped pose.
Developer: `DNTTK_FP_SWITCH_AWAY` / `DNTTK_FP_SWITCH_RISE` (pose override);
`DNTTK_FP_SWITCH_GRIP=0` turns all of D36U off.

Results: every ordered switch among 1-4, twice each: no empty-hand draw near
the eye (before: 11-99 per switch, as near as z -184); films of all twelve
pairs show no flash; pipe bomb throws unchanged (nothing hidden). Matched
captures `research/before-after/D36U/r2-*` (local). Python tests 345 OK.
Seen and not changed: the knife (1 again from empty hands) is the native
unarmed hand, lowered by the D36H4 framing, so only the blade and a corner of
the glove show at the lower right, the same before and after; a possible
follow-up if the user wants the knife presented as a viewmodel.

**2026-12-11 - Done.** User accepted. Before/after captures (local):
`research/before-after/D36U/`.

### D36V - Forearm shakes in climbs with a weapon out

**Status: Done (user-accepted 2026-12-29). Dependencies: D36H5.** Note: [718](../documentation/718-alpha-2-grab-round.md).

In first person the wrist and forearm behind the gun shook during a mantle that begins part of the way up a ledge.

Acceptance: the forearm is still or moves smoothly in every mode with a weapon out, and looks the same otherwise.

Work log 2026-12-29: the upper body kept its running swing through the climb while the gun stood still in the view. The arm now follows the gun's own pose in every mode, not only on the ground and in flight.
Mantle: 6 to 14 pixels rms before, 0.15 to 0.32 after; swimming up to 17 before, 0 after; crouching up to 6.5 before, under 0.5 after. User accepted.

### D36W - Why the first-person weapons and kick look small and detached

Status: In progress (research only; user request 2027-01-02). Depends on D36H, D36J3, D36N, D36O, D14B.

The first-person weapons are the game's third-person models posed in front of
the eye. A few players have said the weapons look small and the kick does not
line up. Find the causes with measurements, compare with PC shooters that do
this well with 3D weapon models (Quake, Half-Life, Hexen II, Half-Life 2; no
sprite weapons, user decision), review the kick the same way, and propose
follow-up jobs with costs and risks.

Acceptance: a written report with every weapon measured, the same measures for
the reference games, the causes ranked by evidence, the kick covered, options
with test pictures from our own game, and proposed follow-up jobs. No gameplay
code changes in this job.

Work log:

- 2027-01-02: research presented, [note 734](../documentation/734-d36w-first-person-weapons-and-kick-research.md). All 14 weapons measured
  against Quake and Half-Life; an independent check of the conclusions corrected
  five of them. Distance makes the Desert Eagle, Gatling and thrown weapons
  small; most other two-handed guns have a normal size and need a better pose;
  the kick's leg should rise from below. Six weapons improve with placement
  alone. Five follow-up jobs proposed. No gameplay code changed. Limits: still
  pictures on one street; ultrawide, climbing and costumes not checked.

### D65 - Left hand meets the crossbow grip

**Status: Done, user-accepted 2026-11-29 (filed 2026-11-29
from a user report during the D17BF10 playtest). Dependencies: D36O (Done).**

User, 2026-11-29: Duke's left hand does not connect properly with the bottom
of the crossbow; review the pose (a small visible tweak, only just noticed).

- Scope: the left hand's hold on the underside of the crossbow. Review the
  pose and close the gap so the hand visibly holds the weapon.
- To confirm at intake: the view or views it shows in (first person, third
  person or both); whether it shows at rest, walking, firing or reloading; and
  whether it predates the D36O weapon work.
- Before changing anything, read the D36 audit
  ([note 257](../documentation/257-d36-first-person-presentation-audit.md)) and
  the D36H5 arm notes
  ([305](../documentation/305-d36h5-contact-arm-rig.md),
  [306](../documentation/306-d36h5-interaction-arm-coverage.md)).
- Identify the presentation owner and try a measured offset with the user
  first, before any rig change.
- Separate from D36O's note on the Crossbow's opening beside the trigger.
- Acceptance: the left hand rests on the crossbow's grip without a visible gap
  in the confirmed views, with matched before/after shots and no change to the
  other weapons. Vanilla unchanged.

#### Work log

**2026-11-29 - round 1: a fixed offset (superseded by round 2).**

- Intake (L, private offscreen runs, player files hash-checked): first
  person only; the Crossbow is key 9 (shared with the Buffalo), record 3,
  display slot 3. The native support fist hung below the wooden fore-stock,
  with the ground showing in a notch between its top-left and the stock's
  front edge, the same at rest, looking up and down, firing, walking,
  running and jumping (the hand rides the weapon matrix). Third person was
  not reported and is not changed.
- Owner (S): `display_arm_matrix` in `recomp/src/ttk/first_person.inc`,
  the left chain hung from the weapon matrix. Slot 3 had no support-grip
  correction (the Gatling, Freezer, Energy Weapon, Buffalo and Shotgun do).
  Predates D36O: D36O changed culling and depth, not the arm pose.
- Change (Modernized first person only): the D36N Shotgun grip becomes a
  per-slot `support_grip(slot)`; the Crossbow gets a whole-chain offset of
  (20, 0, -15) in the gun's own axes, no rotation and no rack stroke, before
  the connected endpoint solve. Bone lengths, wrist rotation, the right hand
  and weapon anchor are unchanged. Chosen from two still sweeps (7 single
  axis placements, then 10 placements at rest and looking down): +x tucks
  the fist under the stock, -z lifts it slightly, nothing shows through the
  top of the stock at the chosen value.
- Developer: `fpgrip ox oy oz [pitch yaw roll]` / `fpgrip off` now tunes
  whichever of the Shotgun or Crossbow is held (session only); A/B
  `DNTTK_FP_CROSSBOW_GRIP=0`. The Shotgun's values and rack are unchanged.
- Evidence (local): `recomp/analysis/d65/` (probe, sweeps, before/after/off
  stills); matched before/after pictures in `research/before-after/d65/`.
- Tests: `ttk-controls-test` 176 groups, `ttk-near-test`, `ttk-input-test`,
  `ttk-aim-test`, `ttk-console-syntax-test`, Python 294 OK.
- Limits: offscreen stills at 1024x576, one level-1 spot; not checked
  crouched, swimming or through the draw and switch.

**2026-11-29 - round 2: the glove seated on the stock (Needs playtest).**
User, on round 1 (`research/screencaps/crossbow.png`, a medieval level):
worse than before; the left hand no longer touches the crossbow at all.

- Cause of the miss (S/L, lab log of the support wrist in gun axes and a
  RAM dump of the hand and Crossbow meshes): the wrist joint lands at the
  same gun point in every costume (-7, 226, -32) with the same rotation;
  each costume has its own 8-vertex glove box (part 12, joint record
  +0x24). The stock's underside over the hand (mesh 117, keel at y
  248-256) is z 33; the native glove top was z 21.9 (street and lava
  gloves) or 13.7 (medieval gloves): 11-19 units below. Round 1's -15 on
  z moved the glove down and +20 on x slid it under the stock, which only
  hid its top from the eye at the level-1 spot (the views from above read
  as contact); the real gap grew to 26-34 units.
- Change: the fixed Crossbow offset is gone. Each draw,
  `display_arm_matrix` reads the held costume's glove mesh, finds its
  highest vertex along the gun's z under the current hand rotation and
  lifts the whole support chain so it meets the stock (z 34: one unit of
  embedding). It only lifts, in full up to 30 units and fading out by 60,
  so a draw or switch (lifts of 65-142 asked) keeps its native path.
  Firing poses that raise the hand above the stock are untouched. `fpgrip`
  still adds a developer offset; A/B `DNTTK_FP_CROSSBOW_GRIP=0`.
- Evidence (L): lifts at rest 12.1-12.5 (street, lava) and 20.3-20.4 (two
  medieval glove meshes) as computed; seat off/on pairs in four costumes
  (slots 2, 4, 6, 7 of private card copies), firing in the medieval
  costume. Pictures in `research/before-after/d65/`. The draw itself was
  not captured (the switch sequence kept the Desert Eagle); only the
  logged lifts cover it.
- Tests: controls 176 groups, near, input, aim, console syntax, Python 294
  OK. Remaining: the user's playtest, especially in the medieval costume.

**2026-11-29 - closeout (Done).** User accepted. The round 2 glove seat is the
accepted build. Not covered by pictures: the Crossbow draw (logged lifts
only), crouching and swimming.

### D12H - The original kick starts when the view changes

Status: Done, user-accepted 2027-01-02. Depends on D12A, D12E3.

Reported while trying the D36W kick: changing views started the original's kick,
and near the end a pistol, a kick and a crossbow seemed to go at once with Duke
unarmed.

Confirmed: with the Boot selected and Fire held, changing from first to third
person starts animation 112 to 115 (6 of 6 tries, with and without the D36W trial
values). The session log shows 113 to 115 at four changes. Cause, from the code:
the first-person kick takes an original request only from half of the view blend
(`kick_eye_ready`, `fp_blend>=0.5`) and the third-person kick only at its end
(`tp_kick_convert`, `fp_blend>0` returns), so a request in between runs as the
original. It lasts about a second and can overlap the next first-person kick.

Also reported: Duke creeps forward while kicking in third person. That was the 35
unit step of D12E1, taken on every kick: held kicks chain every 350 ms, so about
100 units a second. The user chose to remove it.

Acceptance: no original kick at any point of a view change, in either direction,
with Fire or Q held; the quick kick carries on in the new view; Vanilla and the
ORIGINAL third-person kick unchanged; the weapon report reproduced or ruled out.

Work log:

- 2027-01-02: three fixes and a log; no framework change.
  - View change (`kick.inc`, `tp_kick.inc`, `shortcuts.inc`): a kick asked for with
    Fire or Q between the two views' own ranges waits (`kick_wait`) and starts as the
    new view's quick kick; a chain carries on across the change. KICK: ORIGINAL still
    gives the original kick on the way to third person.
  - The step is gone (`tp_kick_step`).
  - Weapons firing while unarmed: reproduced and explained. Cause: D08Z13
    (`fire_cross_obstacle_refuse`). Fire held while walking into a wall lends Duke a
    ready weapon pose (5) so that the original does not climb; it was put back only at
    the fire request, after the upper-body code of the same update had taken it for a
    drawn weapon and started the firing pose. Equipment stayed 0, and every later click
    fired the weapon drawn last, along with the kick. The code before this job does it
    too. The pose now goes back at the next animation start (`0x800493a4`), before that
    code. `weapon_ghost_guard` repairs a game saved in that state and logs it; the guard
    did not act in any test run.
  - `action_log.inc`: kicks, shots and weapon changes with the view and poses go to the
    session log as `[TTK action]` lines (Modernized, at most 3000 a session).
  - Evidence, private offscreen runs: 36 view changes with Fire and 36 with Q held, no
    original kick in the game's log; 35 of 35 still original with KICK: ORIGINAL; 0 units
    moved in 4 s of held kicks. Three random-input runs that each reached the unarmed
    firing twice before (also on the previous code) gave 363 inputs without one shot.
    `ttk-controls-test` passes with a new group for the lent pose; Python suite passes.
  - Limits: the weapon fired is the one drawn last, so a pistol and a crossbow in turn
    fit this cause, but that exact pair was not reproduced. Vanilla was not run; every
    change is behind the Modernized check.
- 2027-01-02: User accepted.
