# D23AS - Frame drops with several explosions at once

2026-12-11. Status: Done, user-accepted 2026-12-11 (follow-ups D23AT, D23AU). Job:
[D23AS](../jobs/campaign-performance.md#d23as---frame-drops-with-several-explosions-at-once).
Modernized only (activated with the other native entries in
`frame_replay.cpp` `activate()`); Vanilla never runs it.

## What the drops were

Lab: the case savestate (HOG HEAVEN, a copy of the user's slot, loaded on a
private run), offscreen at 180 Hz on the desktop with the player's profile.
The scenario draws the Holy Hand Grenade, throws it at two pig cops, then
throws and detonates pipe bombs (`recomp/analysis/d23as/lab.py`, local).

- **Real drops, not presentation stepping.** After the grenade killed the
  two pigs, the game updated every 5-7 fields (8.6-12 updates a second
  instead of 30) for 1.3-1.8 s; the pipe bomb detonation gave 3-field
  updates (20 a second) for about 0.7 s. Presents stayed at 180 a second and
  the emulation thread at about 40% busy: the guest ran out of emulated CPU
  time, not the host.
- The `[TTK hitch]` lines count host fields, so they cannot show this; the
  spike trace with guest cycle marks can (below).
- **Cause:** the game's particle system. A blast with kills makes a few
  hundred gibs, body parts, debris chunks and sparks. Every update each one
  integrates its motion, looks up its cell (`0x8005d790`), spins, and traces
  its path through the level (`0x8008e1c4` -> `0x8008dd60` -> `0x80060980`).
  From the spawner tick to Duke's update the world cost rose from 35-57k
  emulated cycles to 1.0-2.2M. Turning collision off after the blast still
  left the drop, so the cost is spread over all per-particle work. Then the
  effect draws of the view composition (the particles, blood and scorch
  decals, bullet holes and blood objects, two effect lists) add 0.6-0.9M
  cycles per update for about two seconds.

## The particle system (SLUS-00583, read-only)

- Live list head `0x800dd7f0` (+0 next), free list `0x800dd7f8`, free count
  `0x800dd800`.
- Creator `0x8008f150(desc)`, flags `desc+0` (kind = flags & 0x1f), 18 call
  sites. It is the only caller of the allocator `0x8008ce24`.
- Update: the world update `0x80025ac8` calls `0x8008f040` (field delta,
  `*(s0+0x2650)`), which calls the walk `0x8008ee34(head, step)`:
  `for(r=head;r;r=next) {next=r->next; if(0x8008e668(r,step)) {0x8008cdfc(r); 0x8008ce64(r);} ++n;} return n;`
- Physics `0x8008e668`: kind table `0x800170dc` (19 entries), integration
  `0x8008d914`, cell lookup for every particle, spin angles at
  +0x24/+0x26/+0x28 with rates at +0x48/+0x4a/+0x4c, collision when
  flags & 0x30000.
- Record: position +0x10/+0x14/+0x18, room +0xe, flags +8.
- Draw: `0x8008efd0` (from the composition at `0x8002e7f0`) calls the walk
  `0x8008eeb0`.
- The thrown explosives use the same system.

Creators measured in the scenario (`DNTTK_DEBRIS_CENSUS=1`):

| Call site | Made | Flags | What |
|---|---|---|---|
| `0x8006d678` | 165 | `0x406` | explosion debris |
| `0x8006d814` | 682 | `0x700-0x707` | explosion sparks and chunks |
| `0x8009be24` | 160 | `0x04002700-0x0400270f` | gib burst |
| `0x8009d8c4`, `0x8009e880`, `0x8009ed74` | 181 | `0x0d010700` | body parts |
| `0x80071764` | 2 | `0x09030700`, `0x29030700` | thrown weapon |
| `0x80081638` | 8 | `0x01010700` | other (stays billed) |

## The fix: cosmetic work off the emulated clock

The user chose host-side debris: purely cosmetic particles stop charging
the emulated CPU and are drawn blended at 180 Hz, while gameplay particles
stay in the game as they are. This is an explicit exception to the cycle-billing rule
(CPU SPEED stays 150%), for cosmetic-only work, like the host-only dynamic
lights. Everything runs the game's own code: nothing is re-simulated on the
host, so the motion and collision are the original's by construction.

`recomp/src/ttk/debris_clock.inc` (in `native_pose.cpp`) registers native
entries (D17BF10, `dirty_ram_register_native_function`; no codegen change,
savestates keep working):

- **Creator `0x8008f150`:** runs the original through the entry and marks the
  new record cosmetic when the call site is one of the six cosmetic sites
  above. Every record is made here, so a reused record is always marked again.
  Cosmetic creations run inside a `psx_cycles_free` span. Records alive at a
  savestate load are unmarked (billed) until they are made again.
- **Walk `0x8008ee34`:** an exact port of the 15-instruction loop (its
  frame, its saved registers, the count incremented before the removal as
  in the delay slot) that dispatches the original physics `0x8008e668` and
  the removal `0x8008cdfc`/`0x8008ce64` for each record. Runs of cosmetic
  records go inside one free span; gameplay particles are billed as before,
  and the loop's own instructions are billed for them at the fast timing's
  rate (400/256 cycles per instruction, 6 per RAM load).
- **Effect draws:** the particle draw walk `0x8008eeb0`, the decal queue
  `0x8009b750` (note 348), bullet holes and blood objects `0x800a29a4`
  (notes 418, 348) and the effect lists `0x800390b0` and `0x80038e5c` run
  through their entries inside a free span: the same instructions, packets
  and writes.
- None of these runs while a redraw worker replays or captures a frame
  (wrapped writes, as `native_draw` checks). Free spans never nest.
- The framework's native entry table grew from 8 to 16 slots
  (`dirty_ram_interp.c`, its test, the exported patch).

**180 Hz:** each captured gameplay image records the live particles (record,
creation generation, position, the three angles; `frame_replay.cpp`
`capture_state`). A redraw's parameters carry the in-between values for
every particle present in both images. They are matched by record and
generation, so a reused record never slides from the particle it held before,
and jumps over 1536 units hold as for objects. The worker writes the values
into its image's records before drawing (`append_parts`, at replay start
beside the matrix patches). This is presentation only.

## Results (lab, desktop, same scenario)

| Run | Updates over 2 fields | Worst |
|---|---|---|
| Before | 45-60 (grenade aftermath 5-7 fields, pipe bombs 3) | 7 fields |
| Particle walk off the clock | 45 (3 fields) | 6 |
| + effect draws | 2 | 6 |
| Final (+ creations, blending) | 4 of 1030 | 5 |

- Cycles taken back in the run: particles 65M, effect draws 157-208M,
  creations 1.5M.
- Presents stayed at 180 a second, with no misses.
- Host emulation time in the aftermath: 26.6 ms per update (unchanged: the
  same code runs) against a 33.3 ms two-field update. The desktop fits; the
  field laptop is the open question.
- **Remaining:** one 5-6 field update at the blast instant itself. The radius
  damage `0x800a9bf8` costs 0.83M cycles: the kills through the per-object
  damage handlers (jalr at `0x800a9758`, about 0.55M) and the damage line of
  sight traces (0.2M). That is gameplay and stays billed; the body-part
  bursts inside it are 86k.

**Exactness:** `DNTTK_DEBRIS_CHECK=1` runs the original walk and then the
port from the same state for every walk and compares RAM, scratchpad and
registers. In 564 checked walks no particle, actor or level state differed.
The only differences were the BIOS kernel's interrupt frame (below
0x80010000) and five interrupt-driven words (`0x800c79d8` tick count,
`0x800e2328`, `0x800c78f0`, `0x800d1610`, `0x800e20b8`). The same five
differ with every particle billed (`DNTTK_DEBRIS_BILLED=1`), so they come
from the comparison: the second run starts later on the emulated clock.

## Developer switches

- `DNTTK_DEBRIS_CLOCK=0`: the original walk, creator and draws (A/B).
- `DNTTK_PARTICLE_BLEND=0`: no particle in-betweens.
- `DNTTK_DEBRIS_CENSUS=1`: creators by call site, live records by creator,
  cycles taken back per effect draw.
- `DNTTK_DEBRIS_CHECK=N`: the exactness check every Nth walk.
- `DNTTK_DEBRIS_BILLED=1`: the port with every particle billed.
- `DNTTK_CYCLE_FUNCS=addr,...`: emulated cycles per listed function, callees
  included.
- `DNTTK_CYCLE_MARKS=1` with `DNTTK_SPIKE_TRACE`: the guest cycle count at the
  first entry of each hooked address in a spike update (`modern_controls.cpp`).

## Playtest

At 180 Hz on the real display: HOG HEAVEN from the start, pipe bombs and the
grenade into groups, several bombs at once. The game should hold its pace
through the gibs and smoke. Gibs and debris should fly smoothly between
updates. The blast moment itself may still show one short hitch.
