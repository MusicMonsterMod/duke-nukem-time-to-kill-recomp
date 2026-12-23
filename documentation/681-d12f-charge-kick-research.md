# D12F - First-person kick speed in third person (research)

2026-12-23. Research only. No repository file, build, game run or commit. The page is
[third-person-charge-kick.html](artifacts/third-person-charge-kick.html).

Labels: **C** computed from the code, **L** logged in an existing project note, **S** outside
source, **I** inference. Nothing here was measured in the game for this job.

Line numbers: `kick.inc` and `modern_controls.cpp` at `7d4b4b4`. `tp_kick.inc` was being edited
by D12E3 during this work, so its lines are given by function name, with the working-copy line
as seen on 2026-12-23.

## Answer

Remove the speed cap when Duke is running, and give the right (support) leg a running hop timed
to the kick. The boot plants under the strike, stays still on the floor while Duke passes over
it, and pushes off into the next kick. Travel then equals first person, 100 percent of running
speed, against about 32 percent today. Standing and walking kicks stay as they are.

## Why third person is slow

- `tp_kick_pace()` (`tp_kick.inc:143`) limits each ground step to `modern_walk_pace` while
  `tp_kick_slowing()` is true, from the press to 350 ms (`:142`). Called at
  `modern_controls.cpp:2437`. Paces: 2030 walk, 9520 run (`:98`).
- First person has no cap and no forward step. `kick_update` never touches travel.
- Held kicks restart at the first update at or after 350 ms (`tp_kick_update`, `:177`), so the
  cap almost never lifts.
- **It does lift for one update per chained kick (C).** The original player update calls
  movement first (`0x8005a210`, from `0x80041b2c`) and the kick update later (`0x80058120`,
  from `0x80041c3c`). At 30 Hz movement sees 366.7 ms, no cap, and takes a full running step;
  the kick then restarts. Held running kicks therefore alternate ten walking steps with one
  running step. This should feel like a stutter; not confirmed in play.
- The cap does not stop the slide, it shortens it. At walking pace the planted foot still moves
  with Duke.

## Speeds and distances (C)

30 player updates a second, nominal dt 10.5, flat ground, no obstacle. One velocity unit is
`dt/1024` per update. Run 2929 units/s, walk 624 units/s. Note 156 measured 49.7 and 10.5-10.8
units per vblank, that is about 2980 and 640 units/s (L), so the model is about 2 percent low.

| Running | First person | Third person today | A running kick | C softer brake | D no brake |
| --- | --- | --- | --- | --- | --- |
| Average, kick held (units/s) | 2929 | 929 | 2929 | 2098 | 3024 |
| Share of running speed | 100% | 32% | 100% | 72% | 103% |
| Travel in the 450 ms of one kick | 1318 | 585 | 1318 | 1013 | 1353 |
| Time between held kicks | 467 ms | 367 ms | 367 ms | 367 ms | 367 ms |
| Kicks per second | 2.1 | 2.7 | 2.7 | 2.7 | 2.7 |
| Travel per held kick | 1367 | 341 | 1074 | 769 | 1109 |
| Support boot slide per held kick | not shown | 341 | about 0 in the design | 769 | 1109 |

B (kick over the run) has A's speeds. Today's figures include the 35-unit step. At 20 updates a
second today's average is about 1000-1050 units/s, still about a third. A walking kick is not
slowed by the cap; it gains the 35-unit step. Real run steps pulse by roughly 25 percent
(note 151, L); the model uses the average.

## Everything else compared

| | First person | Third person quick kick |
| --- | --- | --- |
| Length | 27 host frames, 450 ms (`kick.inc:69`) | 450 ms (`tp_kick_total`) |
| Chain | after 27 frames (`:295`) | from 350 ms |
| Hit window | frames 8-20, 133-333 ms (`:70`) | 133-333 ms |
| Sphere calls per kick at 30 Hz | 6-7 (C) | 6 (C; note 382 logged about 6) |
| Damage per call | update delta x 20, x 80 on steroids | the same |
| Reach | 340 along the view from the eye; pulled to a target within 480 (`:76`) | 460 ahead of the body, 60 above the pelvis; the same 480 pull |
| Sphere radius | 96 | 96 |
| Step | none | 35 units at 125 ms, ground only |
| Fire during the kick | yes | yes, arms and chest keep the aim |
| Crouched | yes (note 65) | no: only idle 63, gaits 72-79 and jumps (`tp_kick_ready`) |
| In a jump | yes, no travel change | yes; the cap is in the walk and run handlers, so it does not apply |
| Hit effects | thud | thud, spark, 50 ms pose hold, camera punch |

So damage per kick is on par and third person already kicks about 27 percent more often. Speed
is the main gap. The pose hold on a hit does not stop travel.

### Separate finding: the jump kick hid the kicking leg

**Confirmed in the game and fixed in D12E3 (note 680); the text below is the finding as written.**

In `tp_kick_pose` the line `if(tp_air && j>=1 && j<=3)` (`tp_kick.inc:319` working copy, `:298`
in `7d4b4b4`) keeps the live jump pose on joints 1-3 and calls them the support leg. Joints 1-3
are the left leg: Duke's rig maps them to records 10-12, which `ttk_quick_kick.py` calls
`KICKING`. The rule was right for the right-leg kick of revision 2 and was apparently not
flipped when revision 3 moved to the left leg. By the code, an airborne kick skips the kicking
leg and poses the other one. The fix looks like `j>=5 && j<=7`. Read from the code and rig, not
seen in the game. It also affects options A and B, which reuse this idea.

## The run Duke already has (C, decoded locally)

- One cycle, clips 76 plus 78, is 180 ticks: about 571 ms and 1725 units. A step is 286 ms.
- Each foot is down for about 60 ticks (190 ms), with airborne gaps. It sweeps about 485 units
  under him while he travels about 560, so the original run itself slides a little.
- Pelvis height moves between 492 and 553 over the floor. The standing pose the kick was solved
  for is about 497-508. The kick writes no height, so today's support boot can sit up to about
  45 units off the floor or 15 into it while running.

The useful match: a 485-unit sweep at 2929 units/s takes 166 ms, and the hit window is 200 ms.
One planted step fits under the strike.

## Options, ranked

| Rank | Option | Look | Feel | Risk | Code |
| --- | --- | --- | --- | --- | --- |
| 1 | **A. Running kick**: support leg hops in time with the kick | boot grips; reads as a charge | same speed as first person | medium: blending, hip turn, floor height | `tp_kick_pace`, `tp_kick_start`, `tp_kick_pose`, `tp_kick_update`, small leg solver |
| 2 | **B. Kick over the run**: only the left leg and pelvis are written | good or odd by luck | same speed | low | `tp_kick_pace`, one branch in `tp_kick_pose` plus hip correction |
| 3 | **C. Softer brake**: ease to 60%, hold to 250 ms, back by 350 ms | slide 2.3 times today's | better, still braked | low | `tp_kick_pace` |
| 4 | **D. No brake** | skates 7 boot lengths a kick | full speed | trivial | `tp_kick_pace` |

B in detail: the right leg ignores the kick. From the decoded run, it is airborne and ahead of
the pelvis at the strike for about 26 percent of press times (height threshold my choice), so
both legs point forward. B is the right first step toward A and its fallback.

Considered and not proposed:

- **Wait for the right stride.** Up to 571 ms of delay, 286 on average. Kills the quick kick.
  A changes the leg to fit the press instead.
- **Speed the run cycle up to match.** One cycle per kick needs 1.56 times the pace, and the
  original track also owns root travel and footstep events.
- **Short lunge with a planted foot.** Root motion adds distance but the boot still slides.
- **Cap blended by speed alone.** At a run it is either C or D.
- **Slide kick or flying kick.** New movement states, hull and landing; firing at risk.

## Recommendation with numbers

1. **When:** latch a "charging" weight at kick start if the run gait is active
   (`gait_running`, `modern_controls.cpp:137`) and `stride_speed` is 6000 or more. Ease in over
   110 ms from the live leg. Ease out over 80 ms to the planted kick if speed falls under 4000
   (wall, enemy, key released). The page shows this when Duke reaches the post.
2. **Speed:** `tp_kick_pace` returns the length unchanged while charging. Skip the 35-unit step,
   so speed is exactly first person's. The walking cap stays for other kicks.
3. **Kicking leg and pelvis:** the new angled boot and big boot clips, unchanged. Same 16 key
   times, hit window, sound and chain.
4. **Support leg while charging:** boot lands at 140 ms, about 240 units ahead of the pelvis;
   planted until about 306 ms, ending about 245 behind; then a 201 ms swing to the next landing.
   Set the sweep to actual speed x 166 ms, limited to 300-520 units, so other speeds also hold.
   Continue the swing by time since the last push-off, not by a fixed 367 ms, because the chain
   time depends on the update rate.
5. **Solve it at run time** as two-bone leg IK in `tp_kick_pose` (hook `0x800411b8`, after the
   channel blends), from the live pelvis height. A fixed clip would float or sink. The same
   method exists in the authoring tool as `ttk_crouch_walk.Leg.solve`; I found no general C++
   version in `recomp/src/ttk`, so this is new code.
6. **Hip turn:** the angled boot turns the pelvis about 40 degrees and the support leg hangs from
   it. Solve the leg in Duke's travel frame, or correct the hip as the chest is corrected now
   (`live (x) pelvis_live (x) pelvis_new^-1`). Without this the right leg swings 40 degrees off
   line. The big boot turns only 11.
7. **Single kick:** blend both legs back to the live run from 350 to 450 ms, as now.
8. **Direction:** forward and up to 60 degrees off, use the hop. Beyond that keep full speed but
   use B's live right leg, since a forward sweep would slide sideways.

No new hook, guest code or generated code should be needed (I). Suggested order: B with the speed
change first as a playable check, then A on top.

Numbers in 1, 4 and 8 are starting values. The page's stand-in uses the 140/306/201 timing and
shows no slide during the plant at a constant speed; Duke's own legs have not been posed.

## Test plan

- Native: `tp_kick_pace` returns the full length while charging and the walk cap otherwise; no
  uncapped update leaks into a chained walking kick; Vanilla and KICK ORIGINAL unchanged.
- Offscreen, 120 updates each: run, run plus one kick, run plus held kick, first and third
  person. Target: third person within 3 percent of first person, no single-update speed spikes.
- Log the support ankle's world position: under 30 units of movement while planted, on both kick
  styles, at 20 and 30 updates a second, and 60, 120 and 180 Hz display.
- Transitions: start a kick at eight run phases; release at 0, 100, 200 and 350 ms; run into a
  wall, a door and a pig cop; stairs and slopes; off a ledge; jump during a kick; land in one.
- Sideways, backward and diagonal charges. Shooting while kicking with pistol, shotgun and RPG.
- Hits: contacts and damage per kick at full speed against first person, same start distance.
- User judgment: look from behind, side and front, then feel over a real enemy charge.

## Questions for the user

1. Which option? Recommended: A.
2. Full speed when kicking sideways and backward too, as first person has? Recommended: yes.
3. Keep the faster third-person kick rate (2.7 against 2.1 a second) once Duke moves at full
   speed? It makes third person stronger. Recommended: keep it, review after play.
4. Not on the page: should third person also kick while crouched, as first person does?

## Other games

Sourced (S):

- **Duke Nukem 3D** (JFDuke3D source, read directly): `quick_kick` counts down from 14 and
  strikes at 8; nothing in `player.c` changes speed for it. The selected boot does: while its
  kick runs on the ground, friction uses `dukefriction-0x2000` with `dukefriction` 0xcc00.
  Repeated to a steady state that is about 52 percent speed (C).
  https://github.com/jonof/jfduke3d/blob/master/src/player.c
- **Deathloop**: the kick must never block player controls; many leg shapes tested in both views.
  The article gives no speed. https://blog.playstation.com/?p=355211
- **Team Fortress 2**: shield charge at 750 units/s, 250 percent; a melee swing ends it.
  Community wiki. https://wiki.teamfortress.com/wiki/Charging
- **Warframe**: some melee weapons can be swung while sprinting; slide attacks are separate.
  Wiki. https://wiki.warframe.com/w/Movement
- **Unreal Engine**: Stride Warping scales step length to actual movement speed.
  https://dev.epicgames.com/documentation/en-us/unreal-engine/pose-warping-in-unreal-engine
- **Foot slide perception** (Prazak, Hoyet, O'Sullivan 2011): slides under 21 mm noticed in most
  conditions. The page refused the fetch; this comes from a search extract of the abstract.
  https://diglib.eg.org/handle/10.2312/SCA.SCA11.287-294

Inference (I): strong charges fold the attack into the run or let it end the run. They do not
brake and restart between hits. I found no official speed or foot-planting data for the Deathloop
or Warframe attacks. Searches on Gears of War, Space Marine 2, Destiny and Mirror's Edge gave only
secondhand snippets or pages that would not load, so they are left out.

## Limits

- Speeds come from constants and call order, not a play session. The held-kick stutter and the
  jump-kick finding need a look in the game.
- The page's figure, run cycle and target post are stand-ins. Its run has no slide by design;
  Duke's original run has some.
- "Boot length" is 150 units, the stand-in's boot.
- The third-person camera is D10I's subject. From behind, Duke's body hides part of the leg, which
  makes foot slide harder to see but does not remove it.
