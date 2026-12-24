# D08AI - What a DUKE 3D play style would take (canceled)

2026-12-24. Study only. Parked, then canceled by user decision (it does not fit the game's levels and balance): nothing of it is in the game or the menu.
Read = from EDuke32's source and CON files; derived = worked out from it. The main movement numbers were then
checked in a running EDuke32 with a tick log.

## Verdict

A project of its own. The run is the hard part: scaled to our Duke's eye height it is 2.19 times ours, and today
the run takes its speed from the animation. Third person needs a new fast run with its starts and stops;
first person mostly needs retiming. The levels were built for about half that speed.

## Reference

Scale 1.245 (derived): Duke 3D's eye is 640 units up, ours 797 (note 397).

| Quantity | Duke 3D in our units | Ours now |
| --- | --- | --- |
| Run | 6443/s | 2938/s |
| Walk | 3222/s | about 720/s |
| Run on steroids | 12886/s | about 4330/s |
| Jump apex, any jump | 1267 | 1076 standing, about 590 running |
| Jump airtime | about 0.6 s | 1.37 s standing, 1.0 s running |
| Running jump distance | about 3860 | about 3080 |
| Fall gravity | 17928/s2 | about 4040/s2 |
| Jetpack climb | 4781/s | 3630/s |
| Fall damage from | about 3800 | about 5900 |

Measured in EDuke32, same scale: run 6398, walk 3263, jump apex 1281 to 1283, fall gravity about 17930 to 18000,
jetpack 4781 up and down, airtime about 0.6 s. A tap and a held jump reach the same height.
Steroids, the running jump distance and weapon timings are from the source only. Duke 3D's eye settles 3 to 4 percent
lower than the source value, so every scaled distance and speed could be that much higher.

One rule moves Duke on the ground, in the air and under the jetpack: 90 percent of full speed in 0.4 s, and a
coast to a stop. No ladders or mantles; a 398 unit step-up, also in the air. Weapon switch 0.63 s.
Shotgun 1.0 a second (ours 1.24), RPG 1.5 (ours 2.24); pistol, chaingun and freezer already match under
WEAPON FEEL RETRO.

## Already in the game

Jetpack EDUKE32, auto aim EDUKE32, weapon feel RETRO, quick kick, instant breath, portable steroids,
earthquakes, security monitors, night vision look, smooth bunny hops.

## Cannot match exactly

Ladders and mantles must stay, or levels cannot be finished. The Energy Weapon, Flamethrower, Buffalo Rifle,
Crossbow, knife and axe have no Duke 3D counterpart. Enemies and level gaps were tuned for our speed.

## Jobs

| Job | Work | Size | After | New animation |
| --- | --- | --- | --- | --- |
| D08AI1 | Speed lab: walls, triggers and gaps at 2 to 2.4 times the run | Medium | - | No |
| D08AI2 | Host-driven ground speed with friction and coasting | Large | AI1 | No |
| D08AI3 | Ground collision in smaller steps | Medium to large | AI1 | No |
| D08AI4 | One jump, fall and jetpack on the same velocity | Medium | AI2 | No |
| D08AI5 | First-person arms, bob and footsteps at the new pace | Small to medium | AI2 | Retiming |
| D08AI6 | Third-person fast run, starts, stops and turns | Large | AI2 | Yes |
| D08AI7 | Water, crouch, steroids and kick at the new pace | Medium | AI2 | Some retiming |
| D08AI8 | Shotgun and RPG rates, weapon switch time | Small | - | No |
| D08AI9 | Damage and enemy balance | Medium to large | AI1 | No |
| D08AI10 | Campaign pass for sequence breaks | Large | AI2 to AI4, AI7 | No |
| D08AI11 | The PLAY STYLE entry | Small | AI2 to AI8 | No |

After AI1 to AI5 it can be tried in first person, before any new animation is made.
The ground probe is about one step long, so a longer step could enter walls: AI3 is not optional.
