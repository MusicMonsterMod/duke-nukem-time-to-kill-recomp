# 587 - D17BF8D1: the second cast list

Job [D17BF8D1](../jobs/graphics.md#d17bf8d1---the-second-cast-list). Modernized
extended only; Vanilla and the `original` draw distance are unchanged.

Status: implemented 2026-11-30, needs the user's horde playtest.

## 1. The problem

`spawn enemy 57 x20` in level 9 seemed to make enemies vanish.
- `spawn enemy` used the level's own spawner rows: level 9 places about 11
  pig cops (type 57). From the 12th spawn on, the farthest live one was moved
  in front of Duke.
- Every spawn also landed on the same spot.
- Beyond that the pool held at most 64 enemies (D17BF6).

## 2. What the game keeps per level (disassembly)

**The row array** `*0x800de720` (0x30 bytes a row).
- Allocated exactly at the level load: the enemy rows `[0, count)`
  (`0x800c56a0`: the file's K enemy rows, then 6 spares from half
  `0x800d253e`), then every placed object's row up to the total `0x800de724`
  (player starts, props).
- Objects keep their row index (object `+0x30`, the player's `+0x30`, the start
  list at `0x800d82f8`), so nothing can be inserted, and nothing can be
  appended inside the allocation.
- The game reloads the pointer at every use; nothing caches it.

**The AI node table** `*0x800d2548` (a pointer), int16 count `0x800d2668` (the
highest file id + 20). Entry layout:

| Offset | Meaning |
| --- | --- |
| +0 / +4 / +8 | position |
| +0xc | 0x8000 = valid |
| +0xe | row index |
| +0x10..+0x1a | six neighbour ids (the patrol graph) |
| +0x1c | owner: 0 free, its own index reserved, an actor claimed |

The brain init `0x800a65fc` claims a free node. A node without links is a
normal state: the game makes such nodes itself (`0x800a5f48`).

**What the game does for rows past its count: nothing.**
- The spawner tick `0x80099530` never visits them.
- The death write-back `0x800964e4` (live count, row flags, position) runs
  only for rows below the count.

## 3. Implementation

### Framework (`memory.c`, `mod_runtime.cpp`, `mod_plugins.h`; patch exported)

- **Size:** Expansion 1 grows from 1 MB to 4 MB (8 MB since D17BF8B, note 588).
- **The first megabyte keeps its layout:** bump allocations from its bottom,
  pinned blocks below `MOD_PIN_TOP` (1 MB). So the D17BF6 pool stays at
  `0x9F0DFB00`, where savestates since D17BF6 hold it.
- **High blocks:** `psx_mod_alloc_guest_memory_high` allocates upward from
  `0x9F100000`. The pinned and high blocks form one span
  `[MOD_PIN_START, MOD_PIN_END)`, which render replay images, the redraw
  workers' page restore and the tracked publish copy as one.
- **Savestates:** a new `PIN2` tail (pinned bytes, high bytes, the span).
  - A load restores each part into a process that allocated the same amount.
  - A `PIN1` save restores the pinned part as before.
- **Test:** `runtime/tests/test_mod_memory_pinned.py` (CI) covers:
  - the old address and the high addresses and bounds;
  - PIN2 into the same and into another high layout;
  - a PIN1 save into a process with high blocks.
- **Verified:** a pristine pinned checkout plus the patch matched all 105
  files.

### Title

**The horde pool** (`enemy_reach.inc`).
- 1,024 slots in a high block (2.1 MB). The level load still sees at most 64,
  because its heap clear zeroes `count * 0x2cc` bytes at the heap's pointer.
- Right after the load sequence the pool grows to 1,024:
  - the extra actors and skeletons are cleared;
  - their table entries point at their skeletons;
  - the level's slot count and live cap become 1,024.
- The 64-slot block stays pinned below it. The two blocks are contiguous, so
  `enemy_pool_lo/hi` cover both.
- `DNTTK_HORDE_POOL=0`: the 64-slot block only.

**The second cast list** (`spawn.inc`).
- **Relocation.** At the first new enemy of a level:
  - the whole row array (with a zero guard row before it) and the node table
    are copied to the horde block at the same indices;
  - both pointers move there;
  - the game's own counts stay as they were.
- **A new enemy** is a row past the total:
  - type, facing, AI kind and `+0x28` come from a row of that type;
  - its own position;
  - flags without spawned, dead or disabled bits and without a script hold;
  - no item (`+0x2c`) and no script tag (`+0x2f`);
  - a node of its own at its spot: valid, linked to the nearest node and its
    neighbours, so it patrols locally.

  The game's creation `0x80098f3c` makes it.
- **Write-back.** `cast_tick`, at the spawner tick, does the write-back the
  game skips for these rows: live count back, the one-shot flag 0x10, no
  actor.
- **Savestates.** The list's header lives in guest memory, so they carry it.
  A level load (new heap arrays) ends the list.

**`spawn enemy TYPE [COUNT]`** (1-256 at once).
- Each enemy uses a level row of that type not in play first, else a new row.
- **Spots:** open floor in rings from 700 units out, front of the view first.
  Each has a clear way from Duke (`view_segment_query`) and floor within 256
  below his feet, at least 260 apart (the item spawn's rules).
- **Nobody is pulled off stage any more.**

**`fighters N` / `fighters default`** (console, this session). How many
enemies the player has not hurt fight at once. The default is the level's own
count, as before. The second cast list's rows join the D17AQ dormancy and
this count.

**Pool-aware checks.** Host checks that assumed rows in main RAM or at most
512 rows now use `spawner_rows_ok` (`enemy_pool.h`: up to 4,096 rows, the pool
block admitted): `cheats.inc`, `shortcuts.inc`, `sleeping_enemies.inc`,
`enemy_reach.inc`, `push.inc`, `spawn.inc`, `dynamic_lights.inc`,
`game_menu.cpp`.

## 4. Tests (private copies, offscreen)

| Check | Result |
| --- | --- |
| Level 9 load | horde pool 1,024 slots at `0x9F100000`; level 9: 1,024 slots (45 at the load) |
| `spawn enemy 57 100` (room 25) | 100 of 100, all new rows (the level's 11 were in play), 100 open spots of 100 tried; live 132 of 1,024 |
| Placement | a crowd standing round Duke on the floor (screenshot) |
| A new enemy shot | health 3,750 -> 2,345 -> 0, died; its row written back (flags 0x10, no actor), live 58 -> 57 |
| Savestate, same process | after 50 more (382 -> 427 nodes) a load returns 382 nodes, rows and nodes in the horde block |
| Savestate, fresh process | the cast list restored (PIN2); spawning goes on from it |
| Speed (180 Hz, CPU SPEED 150%, 132 live, most standing in view) | 8.6-9.4 updates a second with the level's fighters, 7.5 with `fighters 40` |
| Vanilla | `Profile: Vanilla`, 0 native calls |

Native suite 16 programs (`ttk-controls-test` 176 groups), Python 294 OK, the
9 CI runtime tests.

## 5. Limits now

- **Speed.** A crowd standing in view costs about 1.1 ms a standing enemy per
  game update (note 586). 100 in view play in slow motion. The cheap crowd
  draw (D17BF8A step 2 and A2) and the tiers (D17BF8B and C) are what make it
  fast.
- **Hurt enemies stay active for good.** Today they fight outside the
  fighters count (the D17BF3 rule; D17BF8B counts them).
- **The 180 Hz redraw blends at most 64 drawn actors**
  (`frame_replay.cpp`). Beyond that, crowd enemies step at the game's 30
  updates a second in the in-between pictures.
- **Types.** Only types the level loads (D17BF8F and D17BF8G for others).
  `cheats.inc`'s Monsters Off still covers only the level's own rows.
