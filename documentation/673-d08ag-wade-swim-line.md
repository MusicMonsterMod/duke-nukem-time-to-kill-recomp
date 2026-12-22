# D08AG - One line between wading and swimming

2026-12-22. Status: Done, user-accepted 2026-12-22. Modernized (both SWIMMING options);
Vanilla unchanged. Job:
[D08AG](../jobs/traversal.md#d08ag---one-line-between-wading-and-swimming-pig-factory-ramp-softlock).
Builds on D08AC ([note 194](194-d08ac-shallow-water-locomotion.md)) and D08AE
([note 196](196-d08ae-deep-water-entry.md)).

Evidence labels: **R** read from the game's code (disc executable
disassembly); **M** measured in private offscreen runs from a copy of the
player's save (player files hash-checked by every run).

## The report

During the D22H3 playtest, in PIG FACTORY's flooded room (room 71), Duke
walked down the ramp into the water, turned back and stopped floating at its
foot. No key moved him; the session log shows him at (66905, -3953, 47690)
for the rest of the session. Leaving water there had always felt slightly
off.

## The state (M)

Surface idle: mode 4, animation 122, water mask +0x20C set, surface -4096,
depth +0x838 603, support +0x1C8 -3493 (the ramp, 603 below the surface).
Forward, back, strafe, jump and E did nothing; Ctrl (dive) dropped him into
the wade and he walked out. Vanilla, from the same state: the same float.

## Cause: two lines (R, M)

- The swim handler (0x800455bc, jump table 0x80013ed8 by animation - 122)
  hands Duke to the wade when the depth is under 0x281: the idle at
  0x800456e4 writes mode 1, animation 63 and support = surface + depth; the
  strokes (0x80045cb4, 0x80045fc4, 0x80046230) do the same after they move.
- The land handler (0x80055e80) puts a standing or wading Duke back into the
  surface swim (0x80056370: mode 4, animation 122) when the depth is 0x200 or
  more and his chest joint (16, less 0x40) is under the surface (the test at
  0x80056150; the branch at 0x80056240).

Between 0x200 and 0x281, with the chest under water, the two disagree: the
trace showed mode 1 for a moment, then 4 again, every update. Moving, Duke
still progresses a little each update and comes out (the off feeling). Stopped
at the ramp's foot, the idle handler starts a stroke only when its probe
(0x8007be9c, direction 4/5/2/3) finds no obstacle within 0x200, and the ramp
blocks every direction, so nothing moves him.

Ruled out: the depth ray 0x8007c0b0 (800 units down from the body over the
room's floor list) finds no floor at the spot and does not set the depth; a
host stand-up with the idle exit's own writes was taken back by the land
handler at once.

## The fix

`grounded_water.inc`, kind 6 (`grounded_water_wade_band`): while Duke stands
or wades (mode 0 or 1, not airborne) in water with support under 0x281, the
land handler's surface entry is skipped through D08AE's existing patch at
0x80056240, armed only inside the authenticated pre-state frame (caller
0x8005a4f8) and rechecked at every hook in it. The swim handlers' own line
(0x281) then holds both ways, as D08AC's support-based rule already does for
grounded gaits on shelves inside a deeper volume. Deeper support, falls and
landings (D08AE kind 2), dives and every other entry stay native.
Modernized, both SWIMMING options. `DNTTK_WADE_BAND=0` turns it off.

## Evidence (M)

`recomp/analysis/d22h3-water/fix.py` (local), from the private save copy:

| Check | Fix on, first | Fix on, third | Fix off |
| --- | --- | --- | --- |
| W, S, A, D from the stuck spot move Duke | pass (each) | pass (each) | fail (none moves) |
| W walks him up the ramp out of the water | pass | pass | fail |
| Back into the water and out again | pass | pass | fail |
| Deep water still swims; deep surface idle stays a swim | pass | pass | pass |

Vanilla: still floats there (original).

D08AE regression suite (`analysis/d08ae-research/regress_all.py`, local) on
this build: shallow-water gaits at 60 and 120 Hz match the accepted runs
(same clips and frames, no refusals); surface and underwater swimming, the
ORIGINAL option and Vanilla pass as accepted. The jump-physics step stops at
its run jump at depth 640 (60 and 120 Hz): the fixture now raises the water
through a 896-deep volume and Duke enters the surface swim before takeoff.
It fails the same with the fix off (`DNTTK_WADE_BAND=0`), so it predates
D08AG; the walk and neutral jumps at 640 and every case at 128 and 512 pass.
Unit tests: 354 pass (2 skipped).

Left alone at the spot Duke still floats in the surface idle; the fix makes
every direction work from there rather than forcing a stand-up.
