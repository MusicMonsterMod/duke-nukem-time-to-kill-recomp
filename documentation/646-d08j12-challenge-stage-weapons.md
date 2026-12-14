# D08J12 - Challenge stage weapons and the sidearm swap

Status: Done (user-accepted 2026-12-14). Job:
[D08J12](../jobs/traversal.md#d08j12---challenge-stage-weapon-lost-after-a-sidearm-swap).

## Report

On E2C1, E2C2 and E3C1, a mantle while firing gave the climb to the sidearm
(D08Z8, D66E), as designed, but the stage's own weapon never came back once
the trigger was let go. Its number key did not draw it either. Third and first
person behaved the same. On the same stages the ammo box showed the game's
generic belt instead of the weapon's icon.

## How a challenge stage arms Duke (MEASURED)

Lab: private offscreen games (`atlas.Game`: private profile copy, empty
cards), `level force #N`, Duke's inventory words `player+0x2c4 + 4 * record`
(flags) and `+0x2c6` (ammo).

| Start | Held (`+0x3b9` / `+0x3ba`) | Records |
| --- | --- | --- |
| New game, E2C1 (23) | 28 | 28 flags `0x9`, ammo 250; 7 unowned |
| New game, E2C2 (24) | 29 | 29 `0x9`, ammo 8; 28 cleared to `0x0` |
| New game, E3C1 (25) | 27 | 27 `0x9`, ammo 200 |
| `dnstuff` in E1L1, then E2C1 | 28 | 7 `0x1` (plain), 28 `0x9`; 27 / 29 `0x1` |
| `dnstuff` + `dnupgrade`, then E2C1 | 28 | 7 `0x9`, 28 `0x9` |
| E2C1 finished, back in E2L2 (6) | none | 7 `0x9` (the stage's reward), 28 back to `0x1`; mask `+0x85f` = 4 |

So a stage equips the upgraded record itself, owned with the upgrade bit
(`0x9`), and leaves the base slot as it was: unowned in a new game, a plain
weapon in a campaign that already has it. The unlimited-ammo flag
`0x800c3cc4` is set on the stage. The campaign never sets `0x9` on 27-29:
`dnupgrade` owns them as `0x1`, and finishing a stage clears the record and
sets the upgrade bit on the base slot instead (D08G3, note 38). The upgraded
records were already mapped for presentation (D12D `weapon_view_slot`,
weapon feel, aim, switch motion, lights).

## Cause

Every Modernized weapon choice works in base slots 0-14 and asks
`usable_weapon(slot)` (`recomp/src/ttk/shortcuts.inc`), which read only the
base slot's owned bit. On a new game's E2C1, slot 7 is unowned:

- the sidearm return (`climb_fire_ground_restore`, D08J6A / D66E) keeps the
  record it swapped out (28) and waits while `usable_weapon(7)` is false,
  so it waits forever (lab: `swap_from` 28, `ground_restores` 0);
- the number keys (`weapon_command_target`, `select_weapon`) skip slot 7.

With the plain base weapon owned (`dnstuff`) the return worked, which
confirms the cause, but a number key would have drawn the plain Gatling (7),
not the stage's Laser Gatling.

The ammo box (`ammo_hud.inc`, D08A32 / D08A40) keys its icon on the held
byte: 28 has its own icon, 27 and 29 have none, so it fell back to the game's
belt.

## Change (Modernized only)

`shortcuts.inc`:

- `stage_record(slot)`: for 7 / 8 / 9, the upgraded record 28 / 29 / 27 when
  it carries flags `0x9` (the stage's own weapon), else 0.
- `weapon_record(slot)`: the record a request for the slot reads: the stage
  record, else the upgrade of a base slot with bit 8, else the slot.
- `usable_weapon(slot)`: a stage record stands for its base slot (owned,
  loaded by its own ammo); otherwise as before. `underwater_weapon` reads
  `weapon_record`.
- `stage_request(slot)`: every Modernized weapon request (number keys, next /
  previous / last, queued switches and their retarget, swim draws and
  redraws, new-pickup draws) writes the stage record for its base slot, as
  the stage itself does. Elsewhere the request is the base slot as before.

`ammo_hud.inc`: a held 27 / 29 shows its base slot's icon (the RPG and
flamethrower icons, as their upgrades already do). `weapon_pose_guard.inc`:
its stuck-pose repair covers the held records 27-29 too.

Campaign behavior is unchanged: there 27-29 are never `0x9`, so every helper
returns what it did before. Vanilla does not run these paths.

## Verification

`recomp/tools/local/challenge_weapon_lab.py` (new): per stage, from a new game
and with `--stuff`: the stage record held, the sidearm key then the weapon's
key draws the record again, the ammo box draws an icon, and a mantle with fire
held through it ends with the record drawn again.

- Before the fix (new game, E2C1): sidearm during the mantle, then held 4
  for good; `swap_from` 28; key 4 did nothing. Reproduced.
- Before the fix, E2C2 and E3C1 (`--levels 24,25`, the unfixed source
  rebuilt): the weapon's key left the sidearm in hand on both; on E2C2 the
  mantle ended with the sidearm for good (3 failures in 11 checks).
- After the fix, from a new game and with `--stuff`, all three stages: the
  stage record held (flags `0x9`), the sidearm key then the weapon's key draw
  the record again (28 / 29 / 27), the ammo box draws an icon (Laser Gatling
  56, RPG 39, flamethrower 40, not the belt), and on E2C1 and E2C2 a mantle
  with fire held through it plays the sidearm and ends with the record drawn
  again (`ground_restores` 1).
- Campaign, after `dnstuff`: keys 4 / 5 / 8 / 9 draw 7 / 8 / 9 / 6; after
  `dnupgrade` the same base records (the original applies the upgrade bit),
  as before (D12D).
- A `level force` warp from E2C1 into the campaign (E2L1, level 6): records
  27-29 are cleared there (`0x0`), so no stage record reaches the campaign.
- `python3 -m unittest discover -s recomp/tests/local`: OK (2 skipped).

## Limits

- No ledge was found on E3C1 for the lab's mantle (a random search of 90 walks
  from the stage start found none; its crates are objects). The mantle return
  there runs the same code as on E2C1 and E2C2, and E3C1's key and icon checks
  pass, but the mantle on E3C1 itself waits for the user's playtest.
- The lab mantles at known spots: E2C1 `goto 16643 -512 612 272` walked into
  the ledge ahead, E2C2 `goto -20066 -260 1505 240`.
- Entering a challenge stage with `level` keeps the campaign inventory (the
  original's own behavior on these stages: they add their weapon to what Duke
  carries). That is not changed here.
