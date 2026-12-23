# D08Q16 - Two jetpack styles, EDuke32 and Classic, live

2026-12-23. Done. User accepted.

## Report

Changing JETPACK in OPTIONS > ADVANCED did nothing. Cause: the row was a
next-launch row (the runtime cached `DNTTK_JETPACK` at its first use), and
after a relaunch MODERN and EDUKE32 still differed only in fuel drain.

## Change

- Two schemes: `eduke32` (the default, called EDUKE32) and `classic`. The former
  `modern` was the same flight with the original fuel drain; it is gone.
- The row is in OPTIONS > GAMEPLAY and applies on CONFIRM, in flight too:
  `jetpack_classic()` reads `ttk_live_env("DNTTK_JETPACK")` on each use.
- Profile schema 91: a saved `modern` becomes `eduke32`; `classic` is kept.
  `run.py --jetpack modern` is still accepted and means `eduke32`.
- Classic is D08R's scheme, unchanged: the modern camera, mouse and WASD over
  the original flight (J arms, Space boosts, gravity, Shift hover toggle).

Live switching needed three rules (`jetpack.inc`, `jetpack_update`):

| Case | Rule |
| --- | --- |
| Classic to EDuke32 in flight | the fuel clock restarts, so time flown in Classic is never billed |
| EDuke32 to Classic under water | Duke swims at once, as after J (the original has no flight there) |
| Classic pack armed on the ground, then EDuke32 (or a Classic save loaded) | the pack closes; otherwise the original Space takeoff answered a jump |

## Evidence (private offscreen games, the real OPTIONS page, third person)

| Check | Result |
| --- | --- |
| Classic against Vanilla, 60 fields of Square / Space | same lift curve, coast above release and landing height (-9583) |
| Classic hover (Shift), J off in the air | original hover bob; the 108 fall |
| EDuke32 to Classic in flight | falls and lands; J then Space needed on the ground |
| Classic to EDuke32 in flight | height held exactly |
| EDuke32 fuel | 147.3 units a second (61 seconds a pack is 147.5) |
| Armed Classic pack to EDuke32 on the ground | pack closed; Space only jumps; J flies |
| PIG FACTORY, under water | to Classic: swims, J refused; back to EDuke32: J flies |
| Help text | fits its two lines |

Python tests pass (profiles, migration, CLI) and `ttk-input-test` passes.
`ttk-controls-test` compiles with its updated scheme loops but does not link,
as before this job (note 504), so it was not run. Not checked: live switching
in first person, and a gamepad.
