# D22H6 - PIG FACTORY Valve Room Key: standing pickup, closed case, door gap

2026-12-04. Done (user-accepted 2026-12-04). Modernized only; Vanilla unchanged. Job:
[D22H6](../jobs/campaign-performance.md#d22h6---pig-factory-valve-room-key-pickup-hitbox).

## The report

The Valve Room Key (placement row 150) waits in a wall case in room 25 whose
door opens when a crystal goes into socket 14. Walking into the key did not
take it; crouch-walking into it did. The key could also be taken from the side
with the case still closed, skipping the crystal. Asked about the closed case,
the user chose to block it and pointed out that the closed door does not meet
the case. The user chose to move the key forward (option 1 of 2; the other was
a longer reach for this item only).

## Lab

Private copies of the D22H2 lab cards (UI slot 10 = runtime slot 9: key in
the open case; slot 2: case closed, key used). Lab `recomp/analysis/d22h6/`
(local), offscreen, player files hash-checked after every run: `probe.py`
(objects and the touch terms), `walk.py` (steered walks standing and
crouched), `stand.py` (standing contact fields), `hullgo.py` (crouch probe at
704 and 880), `closed.py` (the gate), `look.py` and `ba.py` (shots),
`vancheck.py`.

## What is there (MEASURED)

| Object | Type | Position | Box |
| --- | --- | --- | --- |
| Valve Room Key (row 150) | 154 (item 7) | (47213, -9965, 51852) | radius 73 |
| Case (level object 9) | 977 | (47221, -10084, 51776), yaw -90 degrees | x 47109-47333, z 51579-51973 |
| Door (level object 10) | 978 | hinge (47388, -10081, 51572) | 397 wide; closed yaw 64512 and `+0x35` 0, open yaw 0 and `+0x35` 1 |

- **Touch.** The pickup loop `0x8007fd04` gathers objects through
  `0x80077b5c`/`0x80076d38` (horizontal circle radius + 512 around Duke,
  vertical band radius + 600 around his `+8`) and touches an item when its X
  and Z are each within `max(0x100, +0x5a)` of Duke's center (D26H, D08A41).
  The key's vertical band passes standing (136 off) and crouched (83 off);
  the miss is horizontal.
- **Standing.** The original standing step `0x8007926c` contacts the case
  (`+0x174` = object 9, step onto its top -775: a wall) and stops Duke's
  center at x 47533, 320 off the key. The key sits 120 behind the case's
  front face, so no standing approach could touch it from any side (closest
  319-552 in six walks).
- **Crouched.** The Modernized crouch walk (D08K4, its own probe) reached
  x 47394, 181 off: taken. That is why crouching worked.
- **Closed case.** The touch test never looks at the door. Crouched at the
  case's front corner Duke is within the square reach, so the key was taken
  through the closed door.
- **Door gap.** The door's hinge was placed 55 units in front of the case's
  front face (x 47388 against 47333), so the closed door floated off the case
  with a visible gap at both sides.
- **No Use path.** Use (E) in front of the open case does nothing.

## Change (`recomp/src/ttk/pickup_nudge.inc`)

1. **Key forward once the case opens** (`valve_key_place`). While the door's
   `+0x35` is 0 the key stays at its original spot; once the door opens it
   slides +90 on x to (47303, 51852), 6 a player update, and is relinked to
   its cell with `0x80095cb0`. Standing Duke then stops about 230 off and the
   original touch takes it. The key spins (half-width 37): kept 90 forward
   while closed, as the first version did, it swept 7 past the door's plane
   and showed through the closed door (user report, UI slot 7).
2. **Door onto the case.** A second entry moves the door's hinge -55 to x
   47333, on the case's front face. Closed, it meets the case; open, it swings
   from the case's edge. A D08A41 nudge entry: it matches the exact original
   placement, so fresh loads and every savestate (including the player's) are
   moved once. `DNTTK_PICKUP_NUDGE=0` keeps the original spots (key and door).
3. **Closed case blocks the key.** At the dispatcher's entry (`0x80081a48`,
   called only from the touch loop), if the touched object is this key and the
   door's state byte `+0x35` is still 0, the object argument is swapped for a
   stand-in with type 2. The dispatcher has no case for type 2 and returns at
   once (`0x80082e50`), so the key stays. The other entry hooks there (pickup
   flash, equip-on-pickup, steroids, apartment) see the stand-in and do
   nothing. Log line once per run: `[TTK pickup] level 9 valve room key: its
   case is closed, not taken`.

## Evidence

| Check | Before | After |
| --- | --- | --- |
| Standing walk from the front, first person | stops 319 off, not taken | stops 229 off, taken |
| Same, third person | - | 227 off, taken |
| Standing from the +z front corner, both views | 342 off, not taken | 162 off, taken |
| Crouched, steered walks | taken from 3 of 6 starts (first person) | taken from 3 of 3 starts (front, both front corners), both views |
| Door closed (slot 9 with `+0x35` 0, yaw 64512), crouched from the front and both corners, both views | taken from the corner | not taken (closest 99 off); refusal logged |
| Door open again, same starts | - | taken standing from the front and +z corner |
| Closed case (slot 2), four views | door floats 55 off the case | door meets the case |
| Player's UI slot 7 (private copy): case closed, key saved 90 forward by the first version | card spins through the door | key back at 47213; no card through the door in 12 frames, standing and crouched, front and both sides |
| Same, door opened in RAM | - | key slides to 47303 in about 0.3 s; standing walk takes it |
| Vanilla (`--vanilla`), slot 9 | key (47213, 51852), door 47388 | same; no `[TTK pickup]` line |

Before/after shots: `research/before-after/D22H6/` (local), `ba-before-*`
and `ba-after-*` (open case, crouched views) and `ba-before-closed-*` /
`ba-after-closed-*` (closed case).

## Limits

- The closed-door check uses a lab-made closed door on a slot where the key
  was still in the case; no private slot has the key in a closed case. The
  user's play covers the real order (crystal, door, key).
- A standing start right against the open door's free end is blocked by the
  door panel itself (the original door collision); walking around it works.
- Not checked on the real display or at 180 Hz; the change does not depend on
  either.
