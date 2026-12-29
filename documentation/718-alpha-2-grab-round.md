# D08T14, D08AK8, D08AK9, D36V - Grabs and arms, third round of 0.1.0-alpha.2

Date: 2026-12-29, for the private alpha 0.1.0-alpha.2. Four faults from play, all in Modernized. Each was recorded from the player's own game (read only), repeated in a test game, and measured before and after.

## Pushable objects (D08T14, `push.inc`, `pc_input.cpp`)

The original looks for the object along Duke's facing, within 45 degrees of its face, and only from its idle or walk. A contact comes from the way he moves, so strafing or slanting into it was
refused, and a refused press was spent. Now `push_face_object` turns him square to the face before Grab's Cross reaches the original, and `push_face_restore` puts a refused turn back. `push_wait_stand`
ends the stride or bump. A held Grab is asked for again after a refusal, at one place twice at most, then once he has moved or turned. Standing on top of the object never counts as touching it.

## Curbs and lamps (D08AK8, `high_ledge.inc`, `air_grab.inc`, `pole_grab.h`)

- A top up to 448 units over the feet is one a jump lands on. The scan leaves it out for an automatic grab, not for E.
- A pole or chain asks only when it is near his line of flight and he flies at it. Once asked for, it keeps a wider limit for that flight (`grab_column_kept`), or a small turn lost it.

## One timing (D08AK9, `air_grab.inc`, `ledge_reach.inc`, `switch_motion.inc`)

Three things made the big guns late:

1. After the holster a two-handed gun plays a blend of the arms (upper 0 to 2) with the hands already empty (`+0x3b8` = 0). Catches and climbs of the original wait for it, 0.05 to 0.15 s.
   `grab_stow_tail` lets a catch through it, with the arms on the reach's own clip.
2. The strict aim at poles: above.
3. Crate-type objects (type flags 0xc0) are climbed from the air by our own jump mantle, which takes the sidearm in the hand. Another gun had to be away first. Coming down short of such an object he
   touches it about 0.1 s before the floor, and the holster alone takes 0.13 s. The swap of D08Z8 (another gun gives way to the sidearm at the catch) ran only with fire held. Now an automatic grab uses it too.

The swap at the catch showed no lowering. `sidearm_lower_begin` therefore starts the climb with the gun still in hand and plays its own holster inside it: the draw track backwards (`+0x7e` = 1), at 3x to
fit the view's 170 ms drop; a holster already begun in the air goes on. When the hands are empty the sidearm is drawn. With fire held it is swapped at once, as before.

For the one update with empty hands the traversal arms were drawn close before the eye: a dark slab for one picture in 5 of 14 climbs. The published switch pose has the value 2 at index 9 for
this case, and `first_person_weapon_joint` hides those arms: 0 of 12.

## Steady arms (D36V, `first_person.inc`)

`exact_arm_mode` held for modes 0, 1, 9 and the jetpack. In a mantle (8), hang (6), bars (7), climb (3) and in water (4, 5) the forearm was fitted to an upper clip still in its run swing, while the
gun stood still in the view. It now holds in every mode. Crouching and swimming keep their own roll (`arm_pose_animated`), which is never learned as the rest pose.

## Not covered

- Without sidearm ammo the big gun must be put away first, so a hop that comes down short can still miss.
- Climbs begun by walking (E, AUTO CLIMB) swap at once, as since D66E.
- Third person was not looked at. Ladders and chains with a big gun use the same code as poles and were not measured by themselves.
