# D23AW - The view composition off the emulated clock

2026-12-11. Status: Done (user-accepted 2026-12-11). Job:
[D23AW](../jobs/campaign-performance.md#d23aw---view-composition-and-camera-off-the-emulated-clock).
Follows D23AU (note [635](635-d23au-visual-struggle-points.md)), which found
the game's own view composition the largest billed cost left.

## The question

Every update the game builds its picture with the composition `0x80026164`
(rooms and objects `0x800374cc` -> `0x80031d10`, actors `0x80032e78` and the
object renderer `0x80010000`, Duke `0x800348d8`, water `0x8002ef90`, the
portal walk `0x8006276c`, the projectile and effect draws). Polymorph draws
the picture on the host, but this pipeline still has to run: its packets are
what Polymorph and the redraws read. A `psx_cycles_free` span (D17BF8B,
D23AS) runs the same instructions without charging the emulated CPU. The
rule: what gameplay reads stays billed. So first: what does the composition
write that the rest of the game reads?

## The write audit (new developer tool)

- **Framework** (exported patch): `psx_mem_audit_set(hook)`
  (`mod_plugins.h`, `data_shards.c`, `memory.c`). While set, every guest
  load and store outside exception context and DMA (main RAM and scratchpad,
  any width) calls the hook. It reuses the data-shard recorder's chokepoints
  (the flag routes the inlined loads through them) and adds the byte loads
  and stores that recorder never noted. Off by default; nothing changes in
  play.
- **Title** (`view_clock.inc`, `DNTTK_VIEW_AUDIT=N`, optional
  `DNTTK_VIEW_AUDIT_FN`, `DNTTK_VIEW_AUDIT_FILE`): for N updates, every byte
  the audited routine writes is stamped with the update and the writing
  context; a load anywhere else (the composition's own loads never count) of
  a stamped byte that nothing rewrote since is a reader. Output: write ranges
  and reader groups with the reading and writing functions.
- Runs (lab `recomp/analysis/d23aw/`, local): HOG HEAVEN's spot with the
  flamethrower, FAMILY JEWELS, PIG FACTORY, DUKE HILL, OBEY OR DIE and MINER
  69ER fights (60 updates each, original frame rate so no redraw jobs run),
  and the camera update.

## What gameplay reads from the composition (classified)

Readers outside the frame's own packet submission and flip (`0x8001f074`,
`0x8001f9c4`, `0x8001fe60`, the frame routine `0x8002666c`):

| Writer | What | Reader | Decision |
|---|---|---|---|
| Duke's draw `0x800348d8` (with `0x80032364`, `0x80032944`, `0x800756a4`) | Duke's word 0, `+0x5c`, `+0xe0`, hand and weapon points `+0xbc..+0xc7`, the weapon muzzle `+0x80c` | Duke's update `0x8004e840`, firing `0x8003c500`, the water query `0x8005b85c`, enemy sight `0x800a87cc` | **billed** (one object, 10k-35k) |
| Flamethrower draw `0x8003cca4` | radius damage `0x800a9ee0` for each flame; the flame data at Duke `+0x80c` | Duke's firing logic `0x8003ca54`, the water query | **billed** (105k while firing) |
| Pool deferred free `0x8006d264` | frees projectile records flagged 4 | the pool tick `0x8006cefc` | **billed** (about 2k) |
| Actor aim center `0x80032da4` | `+0xec..+0xf4` (position, raised a third of the height for some kinds) | enemy aim, Duke's targeting | **billed** (about 20 instructions an actor) |
| Eye position `0x80039c7c` (from `0x8002e4d4`) | camera `+0x14..+0x1c`, `+0x34..+0x3c` | the camera update `0x8003ade4`, Duke's update | **billed** |
| Portal walk `0x8006276c` | portal `+6` bit 0 (seen this frame), rewritten with bit 1 kept; room `+0x44` last-seen stamp | traces and sweeps test bit 1 only (`andi 2`: `0x8005ac04`, `0x800a9bf8`, `0x8005d864`); the stamp is read by the room cache check `0x800a8eb4` after the composition | free (no gameplay value) |
| Model and effect draws | the C library `rand()` seed `0x800e81b8` | enemy AI | free: the same sequence continues either way |
| Frame tail `0x80026594` | the frame counter `0x800d2654` (mod `0x800c27bc`) | many | free (four instructions) |
| `0x8002e574`, `0x8002e6d0` | a copy of `0x800da334` at `0x800d6810` | world update | free (one copy) |
| Object renderer, matrix loads `0x800292a0` | scratchpad workspace `0x1f800058..` | the hit test `0x80076330`, the pose | free: leftover GTE work data, not a product |
| Room draws `0x80031d10`, `0x80062b48`, `0x80011020` | object list cursors (`0x8001ca4c`), room vertex colors | list walks, the rocket light `0x8005e48c` | free (iterator state, lighting) |

The billed carve-outs run inside the composition with the span closed around
each call (`bill_calls`), so they cost exactly what they cost before.

**Camera update** `0x8003ade4` (audited separately): it writes a global
(`0x800c3c48`) that enemy AI reads about 550 times an update
(`0x80057230`, `0x80065ff8`, `0x80066130`) and the camera object that Duke's
update and firing logic read. It stays billed, as the job anticipated.

## Change (Modernized)

`recomp/src/ttk/view_clock.inc`: a native entry at `0x80026164` runs the
original composition through the dispatcher inside a `psx_cycles_free` span
(the D23AS effect draws inside it see the open span and run within it). The
five carve-outs are native entries that, only inside that span, close it,
run the original billed and open it again. Not while a redraw worker
replays or captures (wrapped writes), not in Vanilla. `DNTTK_VIEW_CLOCK=0`
keeps the composition billed (A/B). Framework: the native entry table
holds 32 (was 16).

## Measurements (desktop, private offscreen runs, 180 Hz)

D23AU fight lab, same binary, `DNTTK_VIEW_CLOCK=0` (before) against the
default (after). Billed cycles an update (guest-cycle call profiler):

| Scene | Composition before | after | Busy before | after |
|---|---|---|---|---|
| FAMILY JEWELS rest | 489k | 21k | 806k | 338k |
| FAMILY JEWELS fight | 476k | 18k | 804k | 357k |
| FAMILY JEWELS aftermath | 515k | 23k | 843k | 339k |
| PIG FACTORY rest | 346k | 21k | 563k | 255k |
| PIG FACTORY fight | 287k | 20k | 554k | 353k |
| PIG FACTORY aftermath | 416k | 19k | 760k | 368k |
| DUKE HILL rest | 243k | 23k | 684k | 461k |
| DUKE HILL fight | 257k | 22k | 721k | 482k |
| MINER 69ER rest | 241k | 29k | 625k | 423k |
| MINER 69ER fight | 243k | 26k | 684k | 479k |
| HOG HEAVEN rest | 78k | 22k | 547k | 470k |
| HOG HEAVEN, flamethrower | 190k | 140k | 927k | 884k |

The budget is 1.118M an update. What stays in the composition is the
carve-outs: Duke's draw (10k-35k) and, while firing it, the flamethrower's
draw (107k). With the flamethrower at HOG HEAVEN the world update (764k:
the wall jets and the flames' sweeps, gameplay) still gives 10-11 slow polls
in both runs; see D23AZ. Presents held 150-181 a second offscreen in both
runs.

**Exactness** (`DNTTK_VIEW_CHECK=3`: every third composition runs billed,
then again from the same state off the clock with the carve-outs; RAM,
scratchpad, the enemy pool and registers compared, the billed result kept).
FAMILY JEWELS and PIG FACTORY fights and HOG HEAVEN with the flamethrower,
200-300 compositions each:

- Every check: ordering-table and packet links that point into the host
  packet window (`0x80D00000-0x80FFFFFF`) differ, because the host
  allocators place the second run's packets elsewhere. The check counts
  them apart: they are where a packet sits, read only by the GPU's DMA walk.
  The near-clip host cursor is rewound for the second run.
- Most checks: the interrupt-driven words D23AS recorded (`0x800c78c0`
  block, tick `0x800c79d8`, `0x800e2328`, `0x800d1610`, `0x800e20b8`) and
  the BIOS kernel frame. The free span freezes device time, so interrupts
  that fire inside the billed composition fire after the span instead.
- Seven checks in all: the CD library's callback state (`0x800c26a8`,
  `0x800c26ac`, `0x800c26f4`, the callback slot `0x800c9d00`, drive status
  `0x800c9d0c`/`0x800e8138` 0x22 against 0x42: the CD interrupt landing on
  the other side of the composition); dead stack words below the stack
  pointer; packet contents and one packet pointer (`0x800beb00`) in the
  game's own RAM packet arena; the first composition after a level load
  placing its packets in the RAM arena; one word in a particle record
  (`0x801e691c`, one check; not explained, the particle's draw). An early
  PIG FACTORY run also showed 12 words near `0x801d4b80` that the detailed
  rerun did not repeat.
- A second PIG FACTORY recheck: six consecutive checks (155-160) where the
  drawn output itself differed (render context fields `0x800d67a8..`,
  `0x800d68c0..`, RAM packet arena contents, a buffer at `0x801fb000` and
  dead stack). Something the draw reads changed with timing; the trigger is
  not identified. In play only one run happens, so at most a frame's drawing
  differs; no gameplay word differed. Open item for the playtest.
- Never: Duke, the enemy pool, the projectile pool, the camera or the
  scratchpad.

**Picture:** a 180 Hz burst at FAMILY JEWELS with the composition billed and
off the clock: the same picture (mean pixel difference 0.34, the level timer
digits and the sky's drift).

## Developer switches

- `DNTTK_VIEW_CLOCK=0`: the composition billed (A/B).
- `DNTTK_VIEW_CHECK=N`: every Nth composition runs billed, then again from
  the same state with the span and carve-outs; RAM, scratchpad, the enemy
  pool and registers are compared and the billed result kept.
- `DNTTK_VIEW_AUDIT=N` (`_FN`, `_FILE`): the write audit above.

## Limits

Desktop only; the field laptop's margin is not measured. The audit covers
the scenes listed; a level system not exercised there could read something
else the composition writes (the audit is the tool to check it). The
classification of the free flows is static reading of the readers' code.
