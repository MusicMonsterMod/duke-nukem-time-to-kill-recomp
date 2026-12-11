# D23AX - Sprite projectiles blended at 180 Hz

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AX](../jobs/campaign-performance.md#d23ax---sprite-projectiles-blended-at-180-hz).
Follows D23AU (note [635](635-d23au-visual-struggle-points.md)) and D08A58
(model rounds keyed by their pool record).

## How the game draws its rounds (SLUS-00583, read only)

The projectile pool `0x800da978` holds 96 records of 0x60 bytes (flags +0,
position `+4..+0xc`, kind `+0x30`; type table `0x800c4bc0` + 64 x kind).
The composition's projectile loop `0x8006d08c` draws each live record by
kind:

- kind 15 (beams): `0x80072868` (D49C animates them in the redraws);
- kinds 14 and 26 (flames: the flamethrower's stream, HOG HEAVEN's wall
  jets): `0x8006cfd8` queues a fire sprite at `+4..+0xc` (`0x8009b7fc`);
- the rest: `0x8003177c`, which loads one transform (`0x800292a0`, return
  `0x80031900`): a camera-facing sprite (type flag `0x200`) takes the
  camera's rotation, a streak (`0x1000`) its angles `+0x24` stretched by
  `+0x46`, a model round its own rotation; the translation is always the
  record's position.

From the EXE's table: sprite kind 20; streak kinds 13, 27, 31, 35; flame
kinds 14, 26. D08A58 keyed model rounds by their record; the others fell
back to the last drawn object's key, so their redraws used the live
update's position (or, after Duke, no substitution at all): they stepped at
30 a second.

## Change (Modernized)

- **Generation stamp:** the pool allocator `0x8006cd34` (round-robin cursor
  `0x800da970`, called by the launchers `0x800718ac` and `0x8007177c`) runs
  through a native entry exactly as before (billed) and stamps the record it
  returns with a new generation (`native_pose.cpp`, `rounds`). A reused
  record is never blended from the projectile it held before; a savestate
  load clears the stamps.
- **Capture and blend** (`frame_replay.cpp`): each live frame's state
  captures every live sprite, streak and flame record (not beams, not model
  rounds) with its position and generation, in the D23AS particle list
  (the generation's top bit marks a round; the list holds 384 particles and
  the 96 records). A redraw blends the position of every record present
  with the same generation in both frames (the 1536-unit step gate of D23AS
  applies; flames move about 150 units an update) and writes it into the worker's
  copy of the record before the composition runs.
- **Transforms:** for sprite and streak rounds the transform load is neither
  recorded nor substituted (both sides skip it, so the sequence numbers of
  the object before them still match): the redraw builds the quad from its
  own interpolated camera and the in-between position.
- Flipbook frames still change at the game rate (the art); a round appears
  at its spawn point and vanishes at its end on update boundaries.
- `DNTTK_ROUND_BLEND=0` keeps the old path (A/B). Presentation only: the
  allocator runs unchanged, no game state changes (the positions are written
  only in the redraw worker's image).

## Measurements (desktop, private offscreen runs, 180 Hz)

HOG HEAVEN's spot (`goto -27846 524 -56092`), camera still facing a wall jet
(6-12 kind 14 flames alive), 30 consecutive presents, twice each,
`DNTTK_ROUND_BLEND=0` against the default. The flame cloud's centroid and
size per present (bright flame pixels), compared between consecutive
presents:

| Burst | Pairs inside an update where the flames move | Jump at update boundaries (median) |
|---|---|---|
| before, 1 | 0 of 24 | 27.9 |
| before, 2 | 0 of 24 | 62.6 |
| after, 1 | 9 of 24 | 22.8 |
| after, 2 | 24 of 24 | 20.2 |

Before, the jets' flames never moved between updates; after, they move in
the in-between presents and the jumps at the boundaries are a third. The
first after burst caught fewer flames alive in both frames of a pair.
A probe of Duke's weapons showed the flamethrower's stream is kind 14 too.

## Limits

Streak and sprite kinds (13, 20, 27, 31, 35) take the same record path but
were not filmed: the spawned enemies tried in four levels did not fire them
within the probe. No spawn or death artifacts are possible by construction
(records blend only when present with one generation in both frames), but
the user's playtest at 180 Hz is the visual check. Desktop only.
