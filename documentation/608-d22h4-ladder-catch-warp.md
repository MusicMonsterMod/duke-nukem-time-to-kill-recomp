# D22H4 - A ladder grab no longer warps Duke to the top

2026-12-03. Done (user-accepted 2026-12-03).

## The report

Grabbing a ladder sometimes put Duke straight at its top instead of
climbing: the ladder in front of Duke in the user's private UI slot 6
(PIG FACTORY, level 9), twice, after running and jumping at it; the user saw
the same on an OBEY OR DIE ladder and suspected the D08J10 fast ladder start.

## Reproduced

Private copy of UI slot 6 (runtime slot 5) in `recomp/analysis/d22h4/`
(local), offscreen, the player's settings copied (first person everywhere),
probe `grab.py`. The ladder is object `0x801d4054`, type 639, flags
`0x108212` (plain ladder), at (53248, 515, 33812), yaw 5, box
`-190,-1536,0 .. 190,1536,0`: its bottom (y 2051) is only about 513 above
the floor Duke stands on (2564), its top at -1021 meets the platform.

Walking at it with E from about 590 in front (goto 53200 2564 34400 face
180), the D08J1 leap jumps and the catch 148 attaches the ladder on the
jump's first airborne update, with Duke's root still at takeoff height
(2539). The swing takes him down to 2773 (below the floor), the D08J10
handover starts the climb step 188 there, and on the next update the original
plays the top exit 190 (mode 8), lifting him about 3550 in four updates onto
the platform (y -1553). Not every grab: the same approach after another
console command caught at the normal height (1915) and climbed.

LADDER CLIMBING CLASSIC warps the same way after such a catch (148 at 2539,
then 190 at 2735, ending at -1549): the D08J10 entry is not the cause.

## Cause

- **The top exit.** The climb handler asks `0x8007d65c` (direction 0,
  "up") before a step. It probes from hand joints 15 and 12
  (`0x8003964c`) through `0x8007b04c` for a climb object; with none found it
  returns 1, which the handler (`0x80044040` / `0x8004413c`, after
  `0x8007d240`) reads as the top reached: clip 190 onto the platform. With
  the hands below the ladder's bottom the probe finds nothing, so a climb
  started from there leaves at the top.
- **The catch height.** The original ladder catch (`0x8005531c`: mode 3,
  +0x17c, +0x180, then 147/148) calls `0x80055040`, which moves Duke so that
  hand joint 12 (the cached world joint) sits at least 128 inside the
  ladder's box (here: up 523, root 2016).
- **The lost placement.** The D08X reach (`ledge_reach_retry`,
  `ledge_reach.inc`) retries the original acquisition `0x80055208` with Duke
  raised 160, 320 or 480. When a lifted try catches, the host writes him back
  to his real height, which is right for a ledge (`ledge_hang_settle` then
  brings the hang flush) but threw away the original's ladder placement. The
  trace shows `ttk-lift-catch lift=160 turn=0 anim=148 mode=3 y=2539` before
  every warp. A ladder low enough to be caught at takeoff is where the lifted
  try wins, and the D08J1 leap makes those takeoffs common.

## Fix

`ledge_reach.inc`, Modernized only (the reach never runs in Vanilla): a
lifted catch in mode 3 (ladders, poles, chains and climbing walls, all
placed by `0x80055040`) keeps the original's placement, measured from the
real height: the trial raised only the root, not the cached hand joint the
original read, so the correction it wrote applies as it is. Ledge catches
(mode 6) are unchanged. Telemetry: `ttk_input` ->
`controls.ladder_lift_placements`.

## Measured (after)

Same spot, 3 reps per approach, MODERN and CLASSIC:

| Approach | Before | After |
| --- | --- | --- |
| W + E from 590 (34400) | lifted catch at 2539, then 190 to the top | lifted catch placed at 2016; MODERN climbs (y -279 after 4 s), CLASSIC hangs and hang-climbs |
| W + E from 440 (34250) | CLASSIC warped 1 of 2, MODERN 0 of 2 | as above, no warp in 3 per mode |
| E standing 290 in front (34100) | normal catch 147 | unchanged |
| Running from 1390 (35200) | no catch | unchanged |

24 post-fix grabs, no top exit 190. Native `ttk-controls-test` passes, with
a new D22H4 case in the D08X lift group (a lifted ladder catch keeps the
placement, a ladder catch without one and a ledge catch return to the real
height); unit tests 318 OK.

## Limits

- Offscreen and first person only; the user's playtest on the real display
  (PIG FACTORY slot 6, the OBEY OR DIE ladder) is the acceptance.
- The OBEY OR DIE ladder was not located in the lab; the fix is the shared
  catch path, not level-specific.
- An original catch made without the reach retry at a height where the hands
  miss the box would still meet the original's up test; none was seen.

## 2026-12-30: it came back (D22H11)

The last limit above was the case: on a ladder in level 0, room 7, the catch's own swing left the hands 90 under the bottom rung, and
the up test took the top exit. The test itself is now corrected in Modernized, whatever put the hands there: see
[D22H11](../jobs/campaign-performance.md#d22h11---ladder-grab-warps-duke-to-the-top-again).
