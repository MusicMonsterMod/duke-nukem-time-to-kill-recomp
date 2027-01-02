# 733 - D79: a mod system, what is possible and the plan

Date: 2027-01-01. Research and design only: nothing built, no mod loaded, the game not launched for it. Work sizes are estimates.
Mock-up with a sample MODS page and two sample mods written step by step: [page](https://claude.ai/artifact/9iYHECDns28U4ySDAk6MCv), private to the user. Its files and the
research results: `research/d79-mods/`, local.

**Answer: yes, in stages.** Looks and sound first, then text files that change play, scripts and maps last. Each stage is worth releasing alone.

## The design

- A mod is a zip with its own ending (`.ttkmod` is a placeholder; plain `.zip` works too) or an unpacked folder with the same layout.
- Mods live in `mods/` beside `game/`. Dropping a file on the window copies it there. Changes start with the next launch.
- A small `manifest.toml` (id, name, version, author, license, oldest game version), then folders: `textures/`, `sounds/`, `music/`, `models/`, `levels/`, `scripts/`.
- Everything has a readable name (`wall/brick-red`, `plant/cypress`). A file with that name replaces the original; the disc is never changed.
- **The mod at the top of the list wins.** The disc comes last. The MODS page names conflicts. User decision, 2027-01-01.
- Our own MODS page in `game_menu.cpp`, laid out like LEVEL SELECT: switch, order, preview, and whether a mod changes only looks or also play.
- A broken mod is skipped and named; the game still starts. A save records the mods that change play and asks when one is missing.
- Vanilla ignores mods. Picture and model mods need Polymorph.
- No DLL or other native code from a mod, ever. Scripts, when they come, get named game commands only: no files, network or raw memory.
- A mod holds only what its author made or may share, never files from the disc.

## What is there and what is missing (read from the code)

- The framework's `.psxmod` packages (`psxrecomp/docs/MOD_PACKAGES.md`) are in the beta and carry two built-in features. They patch bytes at fixed addresses; they know nothing of
  named textures, sounds or models. Limits: 256 MiB and 4,096 files. The release has no page and no installer for them (`PSX_RECOMP_UI=OFF`).
- **Trap:** `refresh_resources` in `recomp/tools/local/player.py` keeps only top-level names of the data folder's `mods/`. Anything a player puts in `mods/packages` is lost at an
  update or SET UP AGAIN. Shown by running the function on scratch folders. Nobody is affected while mods are not offered.
- `hd_texture_pack.cpp` has no caller in a renderer, and its identity (a whole upload) fits this game badly: each level uploads two large banks. The D16 path replaces one texture.
- World textures, 12 campaign levels: about 2,700 pictures, 7,000 to 10,700 with their palettes, depending on the count. A pack needs one picture recolored by the game's palettes.
- Movies and cards in `media/` already replace the originals by code reading; not tested in the release.
- Meshes: at most 255 vertices. `near_clip.cpp` has swap points, each for one built-in case.
- The weapon table `0x800c4590` has 36 records of 44 bytes; the first 30 are hashed by our guards, and a changed byte turns the Modernized controls off. Apply values in host code.
- Changed level overlay code also fails our identity check. Objects made after a level load share 32 slots with dropped items.
- No cone light, no free inventory entry, no mod keys, no script engine.
- Standing plants in the campaign levels: six prop models (street tree, dead tree, cypress, topiary, potted plant, vine). Grass is a flat floor tile.

## Stages

| Job | Stage | Done when |
| --- | --- | --- |
| D79A | Make room: folder, MODS page, install, skip broken mods, movies and music | A stranger installs a music mod without help, updates the game and still has it |
| D79B | Looks and sound: names, export, textures, sounds, a sample mod, a guide | One level has a texture pack that runs well on the field laptop |
| D79C | Text files that change play: props, pickups, enemies, values, lamps, models | Two mods change one level and both work |
| D79D | Flashlight and the parts it needs | A mod changes the flashlight without our help |
| D79E | Scripts | A script cannot crash the game or reach anything outside it |
| D79F | Maps and new creatures, research first | Duke enters a test room, fights in it and leaves by an exit |

The suggestion is to commit to D79A to D79C and to choose the rest once people make mods.

## Lessons from other games

- Doom PK3, EDuke32: a zip with folders and small text files is enough. A silent autoload folder hides what is active.
- Zelda 64: Recompiled: drop a file on the window, switch it in a menu. It allows native libraries; we do not.
- Ship of Harkinian, Unleashed Recompiled: large scenes from replaced assets alone.
- System Shock 2 (NewDark): mods mirror the game's folders, and DML text patches change single properties of a level, tied to it by a fingerprint. Its `.osm` script modules are native
  DLLs, to be avoided. Example of a plant mod: Vurt's Flora Overhaul.
- PCSX2: freeze and version the texture names before the first public pack.

## Duke3D High Resolution Pack

Its [art license](https://hrp.duke4.net/hrp_art_license.txt) allows altered art in a free, credited mod under a similar license. Condition 3 keeps anything specific to Duke Nukem to
Duke Nukem 3D. Generic surfaces are the clear case. This concerns mods by others or a separate download; nothing from it goes into this repository (D16A stays canceled).

## Open

- Script language: Luau is the suggestion (built for untrusted scripts, MIT). Not tried here, not compared closely, console support not checked. A small trial comes first.
- Where the Flatpak looks for `mods/`.
- The file ending. Graphics memory and frame cost of HD textures on weak machines.
- Cheap experiments before any promise: a hand-made package loading in the beta, a movie in `media/`, an edited placement file.
