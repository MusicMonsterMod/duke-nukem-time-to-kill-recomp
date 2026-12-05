# D56A - Flyer fireballs give light

Status: Done (user-accepted 2026-12-05). Job board: D56A. Builds on D56
([note 442](442-d56-necro-atomic-lights.md)).

The red flyers (enemy type 44) in GOLD AND GUNS fire small fireballs that
gave no light in flight. They now light their surroundings the way the
Necro's blast does since D56.

## Findings

| Item | How the game holds it | Light before D56A |
| --- | --- | --- |
| Flyer fireball | Flyer (type 44, creature class 21) launches projectile type 19 through the launcher `0x800718ac` (`launch enemy ... type 19 weapon 255`); the pool record (`0x800da978`, 0x60 bytes) reads flag `1` in flight, as the Necro's blast; drawn as a sprite: a yellow-white core with an orange rim | default warm launch flash at the flyer, nothing in flight, a default warm spark on a wall hit |

CONFIRMED in the offscreen lab (`recomp/analysis/d56a/`, local, private
apartment card copies): GOLD AND GUNS rooms 16 and 17 (the cavern) logged
only type 19 launches from the level's own flyers; the flyer rooms of
RESISTANCE IS FEUDAL (level 7, room 33) and LET THE GAMES BEGIN (level 11,
room 6) did too. A flyer spawned with `spawn enemy 44` stays inert (as in the
D41I census), so tests use the placed ones. Type 19 is one of the category 5
types note 413 listed as never seen.

## Implementation

`recomp/src/ttk/dynamic_lights.inc`, one entry in `shot_lights[]` on the D56
bolt path (`bolt=true`):

- Type 19: launch flash 1.05 0.58 0.22, radius 2600, 3 ticks (enemy flashes
  x0.8); flight light 1.10 0.62 0.24, radius 3000, with the D56 bolt throb;
  burst 1.20 0.68 0.26, radius 3000, 4 ticks where it vanishes (a hit on Duke
  or an enemy), unless a wall-hit spark is already within 1200 units.
- The flight light is read from the pool every tick, so it goes the tick the
  fireball does; only the short burst follows.
- The radius is a little above the Necro blast's (2600): the flyers fight in
  the open cavern, where the walls are farther than in the mine corridor.
- Console `light bolts off|on` (session) now covers both bolt types; its
  reply names them.

Modernized only, LIGHTING ENHANCED or RELIT on Polymorph; Vanilla and Classic
take nothing (the gates of D41B and D56). Framework untouched.

## Evidence

- Lab, LIGHTING RELIT (the player's setting), GOLD AND GUNS room 16, the
  level's flyers attacking, 6 alternating runs of 120 frames (`light bolts on`
  / `off`), lower half of the view with sprite cores masked: frames with a
  fireball within 1500 of Duke against frames with none, +17.2 red, +6.0
  green, +0.9 blue with the light on, +0.5 red, -1.1 green off (the sprite
  alone). Warm, as intended. Frames with no fireball show no lingering light.
- ENHANCED, the same view earlier in the session: +22 red near against +7 off.
- Matched shots (local, `research/before-after/D56A/`): `fireball-before.png`
  (`light bolts off`), `fireball-after.png` and `fireball-after-ledge.png`:
  with the light the sand ledge, the walls and the pistol take a warm glow
  around each fireball; without it the sprite crosses unlit sand.
- 180 Hz (offscreen, desktop GPU, RELIT, room 16 under fire): 178.9 presents a
  second, 0 waits over 1 ms; GPU clock-weighted 24.1, 20.8, 22.4% on against
  21.5, 21.5, 21.3% off (10 s windows): about +1 to +2.5 points while several
  fireballs fly, inside the run-to-run spread.
- Unit tests (329, 2 skipped), `ttk-near-test`, `ttk-input-test`,
  `ttk-flash-test`, `ttk-live-env-test` pass; `check_jobs` and `check_repo` OK.

## Limits

- Savestate replays were not repeatable enough for an exact same-frame A/B
  (the flyers' flight differs a tick between loads); the evidence is
  statistical plus matched-looking shots.
- In open air far from walls (over 3000 units) the light reaches only the
  flyer and nearby sprites, by design.
- Not judged on the player's real display, not measured on the field laptop.
- Vanilla not launched; the code is gated as noted.
