# 715 - The weapon comes back while Duke keeps jumping

Date: 2026-12-28. Modernized only, every play style. Vanilla is unchanged.

The report: with one jump after another, Duke's arms stay stretched out as if to grab a ledge, and the gun can neither
be drawn nor fired until he stands still. Place: `NAME 0 11918 -6016 40103 202`, hopping onto the ledge ahead.

## Cause (measured, and read from code)

1. A reach needs empty hands. On the way to the ledge GRAB: AUTO / AUTO CLIMB (or a press of **E** in any style) puts the
   weapon away in flight: upper body 5, 6, 0, then the legs' own clip; equipment `+0x3b8` 2 to 0.
2. Nothing is caught, Duke lands on the ledge. The weapon is now owed to him (`restore_owned`), but both ways back, the
   restore (`interaction_restore_ready`) and held fire's draw (`fire_draw_ready`), ask for `movement_ready()`: settled
   walking, the restore for 6 input frames in a row. A chain of jumps has 1 to 3 updates on the ground, the first not settled.
3. So the empty upper body goes on following the legs: the reach 109 and the standing jump 97 both hold the arms up. Fire
   is dropped. Only standing still opens the gate. First-person arms show the same upper body; no separate fault there.

With GRAB: HOLD KEY and no **E** it does not happen in any style. After a tap of **E** it does, in SOURCE, MODERN and CLASSIC.
SOURCE makes it easy to reach: it catches by itself and leaves one update on the ground.

## Change

`src/ttk/air_draw.inc`, one call in the player update. The original takes a weapon request (`+0x3ba`, `+0x224` bit 4) in
the air, as the number keys already use it (D08A36):

- Held fire draws in the air as on the ground. Its Cross is kept off the pad until the weapon is out: unarmed, it is the
  original's reach.
- A weapon put away for a catch comes back in the third update of the next flight. The flight it was put away in keeps the
  hands free to its end.
- Neither while a reach is asked for (**E**, or a direction at a ledge under AUTO).
- Drawn out of the reach 109, the legs go back to the flight clip they came from. Armed in 109, every shot (Cross) would
  ask the original for a catch.

No setting. Consequence: fire pressed with a holstered weapon in the air draws it; it used to do nothing, or to reach.

## Measured (offscreen, level index 0 unless noted, before and after on the same scripts)

| Case | Before | After |
| --- | --- | --- |
| The reported place, hops of 119 updates, SOURCE: longest spell without the gun | 99 to 104 | 32 to 39 (the reaching flight itself, plus the draw) |
| Same, fire held from the fourth second: updates unarmed | 53 of 53 | 2 of 53 |
| MODERN there after a tap of **E** | 90 to 103 | 31 to 40 |
| Holstered, jumping on the spot, fire held 90 updates (SOURCE before; SOURCE and MODERN after) | never drawn | drawn, ready after 4 to 7 updates, for every weapon |

- Weapons 1 to 14 through the reported hops, first and third person: back in the hands, and fire uses ammunition.
- Space held for 24 to 28 jumps with turns, two places in SOURCE and three in MODERN: always back in the hands; with fire held no
  update unarmed. 22-hop scripts (4 to 6 jumps each) through 15 openings of levels 1, 2 and 7, straight and along walls: the same.
- Catches, SOURCE first person, 19 ledges, crates and ladders of levels 0 and 6, seven ways each (AUTO, **E**, fire, **E** and fire,
  holstered, after hops, after a tap of **E**), 120 compared: none lost, one gained.
- Fire pressed inside a reach with a shotgun: drawn after 4 to 6 updates, no hang with it in hand.

## Behavior to know

- The flight in which the weapon goes away stays unarmed unless fire is pressed: the catch may still come.
- Fire during a reach gives the catch up, as it always did for AUTO. **E** held keeps it.
- With thrown pipe bombs still lying about, the pipe bomb slot draws the detonator, as on the ground.

After a review: a loaded savestate clears what the last flight left (`air_draw_loaded`).
