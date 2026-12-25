# D22I1 - Spawn places for flyers and turrets

2026-12-25. Labels: read (from the owned overlays and executable), measured (offscreen runs of the real game with private
settings and cards). Modernized only: Vanilla refuses the command.

## Causes

- **Flyers and swimmers** (44, 847, 848; classes 21, 27, 52) follow no path. They share one flight engine in the overlays
  of levels 2, 3, 7, 11 and 12, and only the level's **flight zones** hold them (read): boxes at `*0x800deb60`, 32 bytes
  each (low corner `+0`, high corner `+0x10`), count `0x800df0e8`. Each update `0x800a0a04` lists the zones around the
  creature, `0x800a0e60` picks targets in them and `0x800a0f4c` clamps to them. It attacks Duke only while he is in one of
  its zones, and never asks the walls. Outside every zone nothing holds it and its target comes from a zone read at address
  0, so it left for that point: the straight lines seen in D22I.
- **Turrets** (204, 540, 605; class 9) are not wall-mounted. The level stands each on objects of its own (read from the
  rows): 540 on a 541, 204 on a 205, 605 on a 607 with three 777 legs.
- **Later spawns failing:** the level was at its live enemy limit (`0x800c56a4` of `0x800c56a8`; BLOOD BATHS starts at 64 of
  64, measured). Asking for a type the level does not place looked the same.

## What it does now

`recomp/src/ttk/spawn_places.inc`, with the geometry in `flight_box.h`:

- A flyer appears about 1500 units ahead in Duke's sight, in the level's own zone if he stands in one, else in a new zone:
  the largest box of open air found on the collision grid around him, along the view first, closed by walls, low ceilings and
  shut doors. The creation's first animation step lifts the creature about 1050 units, so its row starts that much lower.
- The zone table moves to the horde block with the first new zone. It uses the tail of the second cast list's node table, so
  the block's size and layout, which savestates carry, are unchanged. A level load puts the level's own table back.
- A turret stands on level floor at the level's own height, with copies of the objects the level puts under it, facing Duke.
- At the enemy limit the farthest standing enemy past the original radius goes back to its row.
- A single spawned enemy takes a fighting place at once. A type the level does not place is refused with the list.

## Results

`recomp/tools/local/spawn_lab.py` (tracked): placed, held for 3 s, damage per weapon, four later spawns.

| Level | Enemy | Placed, held | Shotgun | RPG |
| ---: | --- | --- | --- | --- |
| 2 | 847 | yes | dies | dies |
| 3 | 44 | yes | dies | dies |
| 7 | 44 | yes | dies in one pass, missed in another | dies |
| 11 | 44 | yes | dies in one pass, missed in another | dies |
| 12 | 848 | yes | dies in a 25 s run; missed in two 8 s passes | dies in third person; missed in two 8 s passes |
| 0, 9 | 204 | yes | dies | dies |
| 1 | 540 | yes | no damage | dies |
| 3 | 605 | yes | no damage | no damage |

848 circles Duke closely, which the lab's aim often trails; the energy weapon killed it in 3.9 s. 540 and 605 match note
412 (original design). Third person was run for 848, 540 and 44 (level 3): placed, held, killed by the RPG.

Savestates (measured, level 3): zones, cast list and flyers come back in the same process and in a fresh one; a level
change drops the added zone. Six at once (`spawn enemy 44 6`) works. Loading a save made before this change was not run.

## Limits

- The box is a rectangle of whole grid cells: in a winding cave it covers the part Duke stands in, and a flyer stays there
  when he leaves, as the level's own do.
- Whether the level's own switch also turns off a spawned 605 was not tried.
