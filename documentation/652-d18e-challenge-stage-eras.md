# D18E - Challenge stage eras: music, sky, ceilings and costume

Job: [D18E](../jobs/campaign-performance.md#d18e---challenge-stages-have-no-music).
Status: Done, user-accepted 2026-12-16. Music, sky, the E2C1 and E2C2 ceilings and Duke's era
costume, built and checked offscreen (Modernized; costume and ceilings in
Polymorph).

| Stage | Level | Sky | Costume | Music |
| --- | --- | --- | --- | --- |
| E1C1 | 21 | LA night, city skyline | modern | Los Angeles |
| E1C2 | 22 | LA night, night mountains | cowboy | Old West |
| E2C1 | 23 | wooden ceiling | medieval | medieval |
| E2C2 | 24 | wooden ceiling | medieval | medieval |
| E3C1 | 25 | none open | modern | Los Angeles |
| E3C2 | 26 | LA night, night mountains | Roman | Rome |

## How a level picks its music

All addresses are in the owned executable (SLUS-00583).

| Address | Meaning |
| --- | --- |
| `0x800257c8` | level start; reads the level index `0x800be570` through the 30-entry jump table `0x800134e0` |
| `0x8003be7c` | select a track: writes the track `0x800c26b4`, start `0x800d7194`, saved position `0x800d7184`, end `0x800d7180` and XA channel `0x800d718c` from the 12-byte records at `0x800c26b8`; no CD command |
| `0x8003bee0` | play a track: the same writes, then Setloc/SeekL and drive state 1 |
| `0x8003b9d0` | per-frame music update, called from the main loop at `0x8001b6cc` |

The jump table by level index:

| Levels | Choice |
| --- | --- |
| 0, 5, 9, 13, 14, 21-26 | select track 0 (Los Angeles) |
| 1-4, 27 | select track 1 (Old West) |
| 6-8, 28 | select track 2 (medieval) |
| 10-12, 29 | select track 3 (Rome) |
| 15-20 | play a random track 0-3 at once (multiplayer) |

Track 4 (XA channel 5) is chosen by no level. A selected track is silent
until the CD player is next started: campaign levels open with a voice
line, and the resume after speech plays the selected track. The challenge
stages have no opening line, except E3C1 (25), so they stay silent until
Duke first speaks; then the Los Angeles track plays. Baseline, offscreen
Modernized: stages 21-24 and 26 at drive state 0, track 0, saved position
at the start; 25 in speech (state 6), then music. This is the original's
behavior, read from its code; it was not compared on the DuckStation copy.

## Music (Modernized)

`recomp/src/ttk/challenge_era.cpp`, on the composition entry `0x80026164`.
While a stage (21-26) is in play, one player, not paused, and its saved
position is still the track start:

- drive idle (state 0, no speech hold `0x800c26ae`): select the era track
  (the writes of `0x8003be7c`), clear `0x800c26fc` and set state 2. The
  game's update then requests GetlocP, finds the head outside the track (on
  the level data) and calls `0x8003bee0` itself, as when a track runs past
  its end;
- speech playing (states 5-7): only select the era track, so the resume
  after the line plays it.

Era tracks (user mapping, 2026-12-14): 21 Los Angeles 0, 22 Old West 1,
23 and 24 medieval 2, 25 Los Angeles 0, 26 Rome 3. Guards: SHA-256 of the
select and play routines, the level's music choice, its jump table, the
track records and the update. Vanilla, two players, replayed compositions,
lockstep modes: no change. `DNTTK_CHALLENGE_MUSIC=0` (developer) keeps the
original silence; `DNTTK_MUSIC_TRACE=1` logs each handover.

A first version called `0x8003bee0` from the hook through
`psx_dispatch_call`. It worked on two stages and then hung the game in
`VSync` (`0x800aee6c`) on the third: a CD routine waiting on interrupts does
not finish inside a host-dispatched call. The handover above makes no guest
call.

Offscreen evidence (`recomp/analysis/d18e/`, local): every stage in state 2
with its era channel (1, 2, 3, 3, 1, 4) and the position advancing from the
first half second; E1C2 through savestate save and load, a death (music on
through the death scene), a restart and then E3C2 (track 3); speech over
the music via D18B. Vanilla E1C2 stays at state 0, track 0, as the original.

## Sky (Modernized)

`sky_borrow.cpp` `lent_skies` now also lends the Los Angeles night set (D17CE)
to E1C1 (21), E1C2 (22) and E3C2 (26), which load no sky. Its horizon
follows the stage's era (user mapping after the playtest, 2026-12-16): the
city skyline of D17CE2 on E1C1, a Los Angeles stage ([note
653](653-d17ce2-city-skyline.md); OPTIONS > ADVANCED > GRAPHICS > LA
HORIZON), and the D17CE1 night mountains on E1C2 (Old West) and E3C2
(Rome). `DNTTK_BOSS_SKY` (`la`, `west`, `off`) switches them with
the boss arenas. A steep upward look still shows the set's dark zenith, as in
the arenas. E2C2 and E3C1 have no open ceilings in play. E2C2 has two black
octagonal openings (rooms 8 and 9).

## Ceilings (Modernized, Polymorph)

E2C1 (23): an open hall. Its two upper rooms (2 and 3, y -6144 to -2048)
end in an octagonal rim at y -6144 with nothing over the columns, while
every other room of the stage has a flat coffered wooden ceiling, one tile
per cell (room 6: texture entry 128, page 8, palette `0x11f8`). E2C2 (24):
two towers (rooms 8 and 9) open at y -5120, shown black; the stage's own
ceiling there is entry 58 (room 14, the same height). A developer study
lent E2C1 a sky first: the LA set showed nothing (only its black zenith is
in view) and the Old West set stopped at a hard edge in room 8. The user
chose the stage's own wooden ceiling for both stages (2026-12-15).

`sky_borrow.cpp` (`ceiling_fills`, in the roof cap builder `find_shafts`)
fills the room's open loop at its top on the room grid, one piece per room
in the cap block, drawn with its room by `host_visibility.inc`:

- the loop: the room's unshared level edges at its top height, chained into
  closed loops; the largest is the rim, smaller ones are column tops;
- a cell wholly inside the rim takes a GT4 of the source entry laid exactly
  as the stage's own ceiling face of that entry (corner order, so winding and
  tile orientation match, and its flags);
- a cell the rim cuts on its diagonal takes the inner half as a GT3 whose
  entry is one of the level's table with the same page and palette and the
  same texels at those corners (all eight halves found one);
- a cell closed by a column top is left open (the column goes on up);
- corners are shared grid points; a rim corner keeps the paint of the room's
  own vertex there, the others take the rim's mean.

Result: each E2C1 hall room 113 tiles and 4 halves (4 column tops left
open), each E2C2 tower 20 tiles and 4 halves. All on the 1024 grid at the
rim's height, in the game's piece format (D17BR checklist). `DNTTK_HALL_CEILINGS=0`
(developer) leaves them open; `DNTTK_SKY_SHAFT_TRACE=1` logs the fills.
Regression: the cap builders' trace on levels 9, 10 and 2 (D66C tiles,
D17BQ reshape, D17BP caps) is identical to the previous build, piece
addresses included (219 lines).

Playtest fix (2026-12-16): E2C2's portal room (room 8) showed a light spot
and a dark band across the new ceiling. Not the fill's paint (all its
corners carry the rim's own `0x232323`) nor a live light: a roof cap piece
has no baked lamp surface of its own, so `near_clip.cpp` gave its faces the
D41P floor bake meant for models (the lamp bake of the floor under the face):
the ceiling showed the portal lamp's pool on the floor below and its shadow.
Roof cap pieces now skip that fallback (`f.hanging`, as a hanging prop) and
keep their painted colors; `DNTTK_POLY_FLOOR=0` or `DNTTK_LAMP_BAKE=0`
cleared it the same way. The other caps (GOLD AND GUNS room 45 and 16,
LEVEL 9 rooms 24 and 26, LEVEL 10 room 7) look the same in an A/B on one
build (only flickering lights differ).

## Costume (Modernized, Polymorph)

Each level group carries its own Duke (hierarchy 1 in its HIE and MOD
files). All six stage groups carry the modern Duke: 19 joints, models 98-114,
texture pages 43 and 45. The era Dukes (groups 1, 6 and 10) have the same 19
ROT joints and parents, joint offsets equal within 5 units, their own meshes
(GT3 and GT4 faces only) and texels in pages 43-46 (VRAM x 704-959). Their
texels cannot go into the stage's VRAM: they cross other models' texels
(the knight 150-170 words, the cowboy a palette row), and the stage's world
and sprites are not counted in that.

`tools/local/build_ttk_costume.py` (build output `ttk-costume.pack`, from the
owned disc, never committed) packs each era Duke's 19 meshes and places the
texel block each uses on each page (its UV bounds, one halfword of border
for filtering) in the second texture bank's free page columns (x 0-191,
y 256-511; x 192-255 holds the D17CE2 city skyline, and the cowboy's own
place is taken there by the sky's cloud deck texture) and the 121 palettes at x 256-447, y 160-255. Each face's page,
palette and UVs are rewritten onto the moved block. Offline check: all
553,147 texels the faces cover sample the same colors from the bank as from
their own group's VRAM; no bank word is written twice or outside the free
areas.

`challenge_era.cpp` copies the era meshes into mod memory for the stage
(again after a loaded state, which restores mod memory), each copy keeping
the id of the stage mesh it stands for, and points every joint record of
Duke's hierarchies (the pristine one at `[0x800ddb14]+4` and the player's at
`player+0x40`) whose mesh is the stage's own for that joint at the copy. A
joint the game points elsewhere (part 21, the held weapon) is left alone.
`near_clip.cpp` draws the copies host side from the bank and never leaves
them to the native routine (which would sample the stage's VRAM at those
coordinates), lit as Duke is; the third-person, first-person and automap
paths all see the costume. Classic, Vanilla, an unmatched stage or
`DNTTK_CHALLENGE_COSTUME=0` (developer): the stage's Duke; records already
dressed are given back their meshes. `DNTTK_COSTUME_TRACE=1` logs the swaps.

The E3C2 arm marking: group 26's VRAM holds 64 other words inside the modern
Duke's arm texels (x 832-847, y 160-223), drawn as a small panel on the
first-person wrist. The Roman costume samples its own texels from the bank,
so the marking is gone in Modernized Polymorph; Classic and Vanilla keep the
original.

Evidence (offscreen, `recomp/analysis/d18e/`, local): stages 22, 23, 24 and
26 dressed (37 joint records each), 21 and 25 unchanged; a savestate saved
dressed on 22, loaded after stage 21, is dressed again with valid copies;
Classic and Vanilla keep the stage's records; first-person arms show the
era's (the cowboy's bare arm, the knight's bracer, the Roman's arm); the
automap sprite follows the costume. Matched shots in
`research/before-after/d18e/` (local).

Limits: the D08A35 cowboy hat fix for the Bio Mask and goggles looks for the
cowboy's neck at joint 15 (group 1's order), so on E1C2 those heads show
without the hat; the D65 crossbow glove lift accepts the copies.
