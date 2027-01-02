# D36W: why the first-person weapons and kick look small and detached

2027-01-02. Research only. No gameplay code, build or setting changed. Evidence
labels: MEASURED (from our running game, our data or the other game's files),
SOURCE (code), INFERRED (judgment).

## Conclusions

1. **Distance makes some weapons small.** Duke's arm is 261 units from shoulder
   to wrist. The right wrist is drawn 409 to 729 units from his own shoulder,
   1.56 to 2.79 arm lengths (MEASURED). This is the main reason the Desert
   Eagle, Gatling Gun and hand-thrown weapons look small.
2. **Most two-handed guns are not small.** They cover 5.1 to 8.8% of a 16:9
   picture, inside Half-Life's 3.8 to 10.6% (MEASURED). They likely look
   detached because the gun's rear and a forearm stay in view and because of
   their pose (INFERRED). The share of the gun off screen is 0% for the Shotgun,
   Buffalo Rifle and Crossbow and 4% for the Gatling, against 4 to 35% for
   Half-Life.
3. **The poses are third-person firing poses with a tilt.** The Crossbow's
   barrel points 65 degrees off the view (MEASURED).
4. **Not main causes:** mesh size (the Desert Eagle is about 1.3 times life size
   at Duke's scale) and the weapon lens (it enlarges 1.60 times against the
   world; Half-Life 2 does 1.51). Coarse art is secondary, and shows more the
   closer a gun comes.
5. **The kick's leg is wrong, not its aim.** The leg lies level from the left
   edge because the hip is drawn 295 units from the real one. It should rise
   from below. At the strike the leg covers 11.5% of the picture and the boot
   1.1%. Damage opens at frame 8 (133 ms), the boot shows at 9 and lands at 11.
6. **Player evidence is small but real:** 3 of 169 outside commenters mention
   size, 1 the kick, within a day of beta 1. Fix it, with a way back.

Body size correction: Duke is 819 units tall as he stands, about 882 straight,
eye at 801. The 1040 in note 631 was wrong.

## Weapons today and in the trial

Cover is weapon, hands and arms as a percentage of the 16:9 picture. Arm lengths
run from Duke's real shoulder to the grip. The trial uses only the existing
`DNTTK_FP_WEAPON_SLOT<n>` and `_TILT<n>` launch overrides.

| Slot | Weapon | Cover now | Trial | Arm lengths now | Trial | Judgment from pictures |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| 1 | Throwing Knife | 1.8 | 5.4 | 1.9 | 1.08 | mixed: large, fills the right side |
| 2 | Throwing Axe | 3.8 | - | 1.85 | - | not improved by moving |
| 3 | Crossbow | 11.2 | - | 1.68 | 1.22 | better, from the turn |
| 4 | Desert Eagle | 1.4 | 2.7 | 2.04 | 1.15 | better |
| 5 | Combat Shotgun | 6.9 | 8.5 | 1.58 | 1.26 | about the same; needs a pose |
| 6 | Buffalo Rifle | 5.1 | 6.9 | 1.56 | 1.02 | better |
| 7 | Gatling Gun | 4.4 | 9.6 | 2.79 | 1.3 | better |
| 8 | RPG | 26.0 | - | 1.72 | - | not improved by moving |
| 9 | Flamethrower | 7.7 | 10.2 | 1.64 | 1.3 | about the same; needs a pose |
| 10 | Energy Weapon | 7.5 | 9.1 | 1.63 | 1.3 | about the same; needs a pose |
| 11 | Freezer | 8.8 | 9.8 | 1.59 | 1.36 | slightly worse; tip at the crosshair |
| 12 | Pipe Bomb | 1.2 | 2.4 | 1.85 | 0.99 | better |
| 13 | Holy Hand Grenade | 2.4 | 5.2 | 1.85 | 1.07 | mixed: large, fills the right side |
| 14 | Dynamite | 1.2 | 2.6 | 1.85 | 0.99 | better |

The Axe was tried closer and became far too tall. The RPG already covers a
quarter of the picture and was not tried.

Trial grips (view units: right, down, ahead): 1 (75,175,270), 4 (78,160,290),
6 (105,165,255), 7 (125,165,330), 12 and 14 (85,135,250), 13 (95,150,270),
3 (95,165,310) with tilt 0,50,0.

Control test (MEASURED): Half-Life's models, scaled to Duke and held where ours
are, shrink from 2.1 to 0.6% (pistol, weapon only) and show sleeve ends.

## Kick variants

| Variant | Values | Result |
| --- | --- | --- |
| Today | `{-170,80,160}`, tilt `{0,12,0}` | level leg, boot 12.5% of picture height wide |
| C | `DNTTK_FP_KICK=-90,240,60`, `DNTTK_FP_KICK_TILT=-22,2,0` | rises from below, boot 15.3%; loses the wind-up; also tilts the door kick |
| K | new keys: hip (-60,290,-50), ankle (-15,195,215) then (22,88,350), sole ahead | boot 25.9%, visible from frame 7; leans left, covers the crosshair |

K was shown by changing values in a private running copy. It is a direction, not
finished work. Keep the plain left leg, no body, H=256, damage and the 450 ms
cycle (notes 65, 261, 303, 308).

## Technical facts for the work

- The near cull comment at 256 is out of date. With the view lock the limit is
  about 40 units at the default FOV, 53 in the coarser case. The lock is off
  while the view blends in from third person, so that change needs a check.
- Motion offsets scale on screen with the gun. They need checking, not
  compulsory rescaling.
- The Laser Gatling fires from the drawn barrel tip: moving slot 7 moves real
  shots. Recheck D49F's barrel line.
- The low Gatling and Knife run under the ammo counter at 16:9.
- Armed climbing and ledge fire use the pistol's placement.

## Proposed jobs (not on the board yet)

1. Placement: slots 3, 4, 6, 7, 12 and 14, then 1 and 13 if wanted. Small to medium.
2. Kick: K's leg path, picture and hit together, separate door kick tilt; then a
   gun dip and a small view nudge. Small to medium.
3. Camera-authored poses for the Shotgun, Flamethrower, Energy Weapon, Freezer
   and Axe, two at a time. Medium per batch.
4. New glove and forearm. Medium to large.
5. New meshes only for guns that still disappoint. Large; style guide 265.

Recommended: 1 and 2, then play before choosing more. Each in Modernized only,
behind a switch back to today's look.

## Checked and not checked

Checked in stills with normal weapon motion: the trial values on eight guns
through a shot and a weapon change, five at 115 degrees FOV, four through the
third-person switch (no blink seen), and the C kick with the trial Gatling and
Knife. At 4:3 the game stayed in third person.

Not checked: ultrawide, armed climbing, swimming, jetpack, costumes, upgraded
guns, hidden targets in a fight, or the view blend frame by frame. Half-Life
and Quake were measured from their files, Half-Life 2 from its public source,
Hexen II from source plus three store screenshots (estimate).

Full reports, pictures and tools are local in `research/d36w/`.
