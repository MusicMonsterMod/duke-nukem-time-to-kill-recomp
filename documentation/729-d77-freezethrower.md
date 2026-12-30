# D77 - FREEZETHROWER

2026-12-30. OPTIONS > ADVANCED > COMBAT > FREEZETHROWER for the Modernized profile: DUKE 3D (the
default) or ORIGINAL. Vanilla always has the original rules. Code: `src/ttk/freezethrower.inc`.
Settings key `freezethrower` = `duke3d|original`, `DNTTK_FREEZETHROWER`, `--freezethrower`.

## The original rules

Every hit goes through the damage table `0x800c5ecc` by the victim's class byte (+0x16).

- Ice is damage type 7, projectile row 13. The first hit takes no health: it sets `0x20000` (frozen)
  and a timer at +0x214, 8 s for enemies, 3 s for Duke. More ice then takes its amount from the
  health and does not restart the timer.
- Any other hit on a frozen enemy sets its health to 0. Duke's touch is such a hit: `0x800411b8`
  sends type 10, amount 1, to what he stands against.
- Flyers (`0x800a383c`) shatter at the first ice hit. The vest pig freezes and never thaws, because
  its controller has no thaw code. The three bosses, the wall gun and the driving robots take nothing.
- An ice round reflects off living bodies (row flag `0x800`), and its mover clears the owner for the
  collision query. So at arm's length Duke's own shots hit him on the frame they were fired.

## The DUKE 3D rules

From EDuke32 and the Duke Nukem 3D 1.5 CON files.

- A shot takes 20 to 27 of 100, halved by each wall or floor it bounced off. An enemy keeps its own
  health and loses the share its Duke 3D counterpart loses.
- The hit that takes the last health freezes. Frozen lasts 4.6 s, then the enemy has 1 health left.
- More ice does nothing to a frozen enemy, and neither does a touch. Any other hit shatters it.
- Duke kicks by himself when he faces a frozen enemy (22.5 degrees either side) within reach, with
  the weapon still up, and again if he missed. Never while frozen, dead, climbing, swimming, on the
  jetpack, pushing or in a scene, or with a wall between.
- A round ends on the body it hits, and passes over its shooter until it has bounced.
- Auto aim with this gun passes over frozen enemies.
- Duke loses the same, armor first, at every difficulty. At 0 he freezes for 4.6 s and thaws with 1 of
  100. Any other hit while he is frozen kills him, armor or not. God mode refuses all of it.

| Enemy | Counterpart, health | At 0 |
| --- | --- | --- |
| Pig cops, lizards and other walkers | Pig cop, 100 | freezes |
| Necros (42, 50, 849, 1057), flyers (44, 847, 848) | Octabrain, 175 | freezes |
| Bystanders | the CONs' TOUGH, 20 | freezes; only Duke's ice hurts them, as before |
| Turret (204) | 40 | ordinary death |
| Driving robots (621, 622, 623) | Drone, 150 | ordinary death |
| Bosses (61, 62, 901) | 4500 | ordinary death; the level-end bosses never freeze in Duke 3D |
| 540, 579, 605 | - | ice does nothing, as before |

## How it is built

- Native bodies on the damage table see each hit first and decline what they do not change. Kills,
  counts and scripts stay the original's code. The original also judges each ice hit, on a lent health.
- The round ends through the mover's own flag (bit `0x40` of its collision flags, `0x8006cee0`).
- The shooter is passed over at the entry of the sweep `0x8006dd2c`, whose a1 is the actor to skip.
- Flyers have the empty class 0 handler while frozen, so they hang still. The class comes back from
  the type table, also after loading a save. Timers that no controller runs down are run down here.
- Nothing is added to a save. Nine code ranges are checked first; if one differs, the original rules act.

## Third person kicks from nearer

Duke 3D starts the kick at 980 of its units, about 1326 here on level ground (Duke is 1040 units tall
here and 643 there; its distance adds the axes and the eye height). In first person that is kept.
In third person the foot is seen, and it meets a pig cop up to about 720 from Duke's root; from
farther out it kicks the air. There the kick starts at 720 plus what he closes in the 138 ms before
the strike (at most 200). A player who stops in those 138 ms can still see it fall a little short.

## Measured in the game

Hits through the game's own damage table unless a line says real shots.

| Enemy | ORIGINAL | DUKE 3D |
| --- | --- | --- |
| 26, 57, 95 | 1 shot, thaw 8.0 s, health kept | 5 shots, thaw 4.5 to 4.6 s, 1 health |
| Bystander 123 | 1 shot, 8.0 s | 1 shot, 4.6 s |
| Flyers 44, 847, 848 | dead at the first shot | 8 shots, 4.6 s, 0 units moved while frozen |
| Vest pig 1044 | 1 shot, still frozen after 11 s | 5 shots, thaw 4.6 s |
| Turret 204 | nothing | 3 shots, ordinary death |
| Robots 622, 623 | nothing | 7 shots, ordinary death |
| Bosses 61, 62, 901 | nothing (code) | 4 shots take 2.8%; killed by ice, the level's exit state follows after 5, 5 and 10 s |

The bosses' health was lowered by the test for the kill.

| Check | Result |
| --- | --- |
| Back turned, walking into a frozen pig cop for 2.5 s | touches, no kick, no shatter; both views, 3 weapons |
| Facing it | one kick, shattered, 1 kill, same weapon up; both views, 3 weapons; in third person also with KICK on ORIGINAL |
| Kick started from | third person 765 to 889; first person 889 to 930 on a diagonal (about 1260 to 1320 by Duke 3D's measure) |
| Bullet, blast and kick on a frozen one | 1 kill each, also 1.5 s later |
| More ice, real shots for 1.5 s | timer ran on, health 1, no kill |
| Saved while frozen, shattered, loaded | frozen again with its timer, kill count back, thawed on time |
| Own ricochet, no armor (real shots, 1 bounce) | 1000 to 1350 of 10000 each, frozen on the 9th |
| Own ricochet, armor 5000 (real shots) | armor took 75% while it lasted, frozen on the 13th |
| Duke thawed | after 4.6 s with 1 of 100 |
| Duke hit for 1 while frozen, armor 5000 | dead |
| Point-blank real shots, before and after the shooter rule | 2 of 3 hit Duke; none |
| Menu | acts on CONFIRM, both ways |
| Vanilla | launched and loaded a game |

## Enemies that carry something

The walkers' death routine (`0x80063f0c`) makes the drop first (`0x80096b98`), before it looks at the kind of
damage, so a shattered enemy drops what a shot one drops. A drop is the item in the enemy's row of the
level table (`+0x2c`); none is random. Enemies spawned from the console carry nothing.

Tables of levels 0-3, 5-12 and 27-29 (the hidden levels 4, 13, 14 and 30 were not read): only types 26, 57
and 95 carry items. No turret, robot, flyer, vest pig or boss does.

| Carrier (level, row) | Item | DUKE 3D: ice, own kick | DUKE 3D: bullets | ORIGINAL: ice, touch | ORIGINAL: bullets |
| --- | --- | --- | --- | --- | --- |
| 7, row 4 | mission 153 | once, taken; both views | once, taken | once, taken | not run |
| 7, row 5 | mission 154 | once, taken | once, taken | once, taken | not run |
| 0, row 18 | mission 154 | taken; both views | once, taken | once, taken | not run |
| 0, row 50 | mission 153 | once, taken; both views | once, taken | once, taken | once, taken |
| 7, row 3 | shotgun 66 | once, taken | once, taken | once, taken | not run |
| 7, row 13 | ammo 562 | once, taken | once, taken | once, taken | not run |
| 0, row 27 | health 594 | once, taken | once, taken | once, taken | once; not taken at full health |

One kill each. Items land 280 to 550 units from the body. For row 18 under DUKE 3D ice the card itself was
not caught lying there: the walk that starts the kick had already collected it. The game refuses the
health item at full health.

## Not done or not seen

- Duke 3D's water drips in the last 1.6 s: no fitting effect was found in this game.
- The vest pig's frozen look was not photographed: the one near Duke blew itself up first.
- Armor takes 75% here and 20 to 49% in Duke 3D. The usual rule of this game is kept.
- 621 shares the robots' rule and was not run.

Tests: `ttk-controls-test` (rules, losses, bounces, shooter, bosses, Duke, kick and its limits),
`ttk-aim-test` (auto aim), `test_player_profiles.py` (setting). Developer: `DNTTK_FREEZER_TRACE=1`
logs every hit, `DNTTK_FREEZER_KICK=0` turns the own kick off, test word `strike=type,amount,id`.
