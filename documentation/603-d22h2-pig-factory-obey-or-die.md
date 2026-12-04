# D22H2 - PIG FACTORY and OBEY OR DIE gates

Status: **Done**, user-accepted 2026-12-03. Modernized only; Vanilla unchanged.
Work log: [jobs/campaign-performance.md](../jobs/campaign-performance.md#d22h2---pig-factory-valve-room-key-path-and-obey-or-die-warehouse-lock).

## Scope

The D22H lab (note 601) could not reach PIG FACTORY's Valve Room Key or use
OBEY OR DIE's warehouse lock. D22H2 verified them by play from the user's
private save states (private card copies only) and fixed what the play found.

## Gates (all pass by play, first and third person)

| Level | Gate | Result |
| --- | --- | --- |
| 9 PIG FACTORY | Lab Key, its lock (slot 18) | taken; doors 16-17 open |
| 9 | Valve Room Key (row 150) | taken crouch-walking into it; standing pickup, the closed-case side pickup and the door gap: D22H6 (note 610) |
| 9 | Valve Room lock (slot 22, type 1002), valve (object 5) | key USED; the shaft floods |
| 9 | Crystals: holders, socket slot 14, portal | a crystal taken back counts as found again (the user confirmed the green mark goes); portal pad, statistics, HOG HEAVEN loads with its overlay equal to the disc |
| 5 OBEY OR DIE | Warehouse Key, lock (slot 20, type 832) | the user: taken without trouble, USED in the mission list |
| 5 | Crystals, portal | the user finished the level |

## Fixes

1. **Swim with no water** (`swim.inc`, `swim_stranded_check`). After the
   valve, taking the Atomic Health at the dry room's doorway left Duke in the
   underwater swim with neither water mask (`player+0x20c`) nor plane
   (`+0x834`); the original never ends that state (Vanilla froze the same way).
   A swim animation (122-133, mode 4 or 5) with no water for 30 calls now
   drops Duke to the floor through D61's `swim_teleport_exit`. With fix 3 the
   room is wet and the guard no longer fires there; it stays as a game-wide
   safety net.
2. **Valve wheel after a savestate load** (`hidden_level_look.cpp`,
   `wheel_cap`). D66A's closed hub lives in a copy of model 482's polygon list
   in mod memory (Expansion 1). A savestate restores the copy but a new process
   starts without knowing it, so the wheel fell back to the native draw and
   flickered. A list in mod memory with the capped layout (15 quads, 2
   triangles, the cap's 2 quads, the end marker) is taken back as ours.
   Before/after shots: `research/before-after/D22H2/` (local).
3. **The Atomic Health room floods** (user choice). Room 31 (x 57344-58368,
   y -15360 to -14336) was the only dry room in the flooded shaft. The game's
   water query `0x8005b85c(flag, &root, room, &depth, &poly)` is now an entry
   hook (`game.local.toml`; one generated line, codegen hash `0xebce51ea`
   unchanged). For room 31 in level 9 it searches room 28 at the root moved
   just past the doorway plane (x 58432), so the room takes the shaft's rising
   surface: dry until the water reaches it, full with the shaft. Duke, the
   camera and objects all see it. The depth is measured at that doorway point;
   Duke is fully under water either way. Developer switch
   `DNTTK_FLOODED_ROOM=0`. Gameplay change: the original's air pocket on the
   way out is gone; the lab's slow route still reached room 68 with 28% air.

## Notes

- Lab input on a private Xvfb display; first fire presses after a load are
  dropped there, so the lab is not evidence about shooting feel.
- Navigation in the flooded shaft (a height limit about 435 below the
  ceiling, the doorway grates, a stall entering room 31 straight on) matches
  the user's experience; not changed.
- The labs stopped short of OBEY OR DIE's Warehouse Key (a pathing limit);
  the user's play covered it.

## Follow-ups

D22H3 (PIG FACTORY crystal UX), D22H4 (ladder warp), D22H5 (atrium ceiling
panels and floor gap), D22H6 (Valve Room Key hitbox), D22H7 (crystal puzzles
in any order), D19Z6 (the cursor everywhere), D19Z7 (the cursor at the display
rate).
