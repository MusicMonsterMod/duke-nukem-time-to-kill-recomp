# 589 - D17BF8C: the horde brain, step 1 (Doom sight)

Job [D17BF8C](../jobs/graphics.md#d17bf8c---native-horde-brain). Developer
horde mode only (`DNTTK_HORDE=1`, console `horde on`; note 588 section 8).
Outside horde mode, Vanilla and the `original` draw distance are unchanged.

Status: closed out 2026-12-01 (user accepted; foundational; continues in D17BF8J). Step 1 implemented 2026-12-01; section 5 (the fight's budget, measured) and the exact class 6 controller shell 2026-12-01; in progress. The work is foundational for the version after the first release; the user chose to keep CPU SPEED at 150% and native code billing the original's emulated cycles (section 5.5).

## 1. Why fighting enemies were expensive in a crowd

Note 588 section 7: with 60 spawned in level 9, each enemy fighting near Duke
cost about 7-8 ms an update, against about 3.5 in a sparse fight (note 580).

**How the game decides an enemy sees Duke [V].**
- `0x800a5958(a0 the looker, a1 a 32-byte segment, start +0 and end +0x10)`
  runs the round segment query `0x8006d980(a0, a1, the looker's room +0x2e,
  ...)`.
- The query tests the world and every actor along the line (actor tests,
  model boxes, skeleton poses).
- The routine returns Duke only when the first thing hit is Duke (type 32),
  otherwise 0.
- Its callers are the brain's sight routine `0x800a5aa8` (return
  `0x800a5c98`, the result stored in `+0x2b0`) and `0x800a59cc` (a node's
  view).
- Near enemies look almost every update. In a crowd the line runs through
  other enemies, so each look poses several of them, and the crowd blocks
  most enemies' view of Duke.

## 2. Step 1: Doom sight

As in Doom (`P_CheckSight` tests only the level's geometry), other monsters do
not block an enemy's sight.

**A native body on the D17BF10 table at `0x800a5958`** (`far_hits.inc`
`doom_sight`):
1. The segment is copied out of the caller's frame.
2. The world line test `0x80060980(start, end, four outputs)` runs as a nested
   guest call (`far_guest_call`, stack and scratchpad restored).
3. If no wall blocks the line, the result is Duke when his body column lies
   on the segment (within 1.5 of his radius, the far-hit column test);
   otherwise 0.

The result goes in v0 and a0, as the routine leaves them.

**When it declines** (and the game's own routine runs):
- outside horde mode or Modernized extended;
- on a wrapped CPU (the redraw check modes);
- when the routine's or the line test's bytes differ from the owned EXE
  (guards).

`DNTTK_DOOM_SIGHT=0` turns it off. It is registered at startup with two
buffers allocated then, so the bump layout does not depend on play.

## 3. Results

Level 9 room 25, horde mode, 60 spawned, first person, firing for 10 s.
Real-time updates a second:

| Fighters | Before (original sight) | Doom sight |
| --- | --- | --- |
| 12 (default) | 8.5 / 8.3 / 7.9 | **19.5 / 18.8 / 17.9** |
| 4 | 29.8 / 24.2 / 19.9 | 30.0 / 27.6 / 28.9 |

(settled / firing / after)

**Behaviour** (10 samples of every live enemy's AI mode `+0x2ab` and sight
`+0x2b0`, 60 spawned):

| Sight | Attacking (mode 2) | Searching (mode 3) | Idle | Seeing Duke |
| --- | --- | --- | --- | --- |
| Doom | 129 | 0 | 119 | 129 |
| original | 50 | 76 | 120 | 50 |

Without god mode Duke died within 6 seconds in both. Behind the front rank the
enemies now see Duke through the crowd and attack, as Doom's do.

**Tests:**
- `ttk-controls-test` 176 groups (stubs for the store callbacks);
- the console syntax test;
- `ttk-aim-test`;
- Python 294;
- Vanilla: 0 native calls.

## 5. What limits a horde fight (measured 2026-12-01)

Level 9 room 25, horde mode, desktop dev build, 180 Hz, god mode. Updates a
second are the game's frame counter `0x800bcba4` over wall time.

### 5.1 Fighters (a crowd of about 45)

**Correction (same day).** These runs turned horde mode on after the level
had loaded, so the live cap stayed at the load's 45 (horde mode grows it to
1,024 only at a level load): "60 spawned" created 15 and "100 spawned" 19, on
top of the level's own enemies. The comparisons between fighter counts hold
for a crowd of about 45 live; the conclusion that a crowd costs almost
nothing does not (section 5.6).

CPU SPEED 150%:

| Spawned | Fighting | Updates a second | Emulation thread |
| --- | --- | --- | --- |
| 60 | 4 | 29.9 | 0.86 |
| 60 | 6 | 26.3 | 0.84 |
| 60 | 8 | 21.6 | 0.79 |
| 60 | 12 | 18.6-19.5 | 0.78-0.87 |
| 60 | 12, stand-in draws not charged (`DNTTK_STAND_IN_CYCLES=0`) | 19.3 | 0.76 |
| 12 | 12 | 19.4 | 0.69 |
| 12 | 1 (11 standing in view) | 30.0 | 0.62 |
| 12 | 12, never seeing Duke (lab) | 20.0 | 0.70 |
| 100, `fighters 1`, near tier 500 | 1 | 30.0 | |

- With about 45 live, the fighting enemies are what costs (60 against 12
  spawned, the same rate); a real crowd is section 5.6.
- Seeing and shooting are not the cost: awake but blind enemies cost the
  same.
- The host is not the limit: the emulation thread is 60-87% busy.

### 5.2 The emulated CPU budget

- CPU SPEED 100%: 12 updates a second; 150%: 19; 200%: 28.8 (60 spawned, 12
  fighting; 200% measured once and not used, section 5.5). The fight is
  limited by the emulated CPU, not by the host or by device waits.
- The flip `0x8001fcbc`: `DrawSync`, then the fields since the last flip; under
  2 it waits for 2 (`VSync(2)`), at 2 or more it waits for the next field
  (`VSync(0)`) and the step is that count plus one. An update whose work
  crosses 2 fields takes 3: 30 updates a second need the work under 2 fields.
- Device-clock timeline of an update (temporary lab hooks): empty, the object
  pass starts 1.69 fields after the flip, a flip every 2.00 fields; 12
  fighting, 2.34 and 3.02-3.2.
- Not the limit (tested): GPU list DMA timing (made instant, lab: no change),
  `DrawSync` timeouts (none), CD (the same music streaming in both), overclock
  pauses (none).
- Lab note: profile values other than 100-200 in steps of 25 fall back to
  150, so runs asked for 250% and 400% ran at 150%; their results were
  discarded.

### 5.3 The class 6 controller in emulated cycles

New `recomp/src/ttk/native_ctl.inc` (developer): the controller `0x80065040`
ported instruction by instruction (`analysis/d17bf12/xlate.py`, which now
translates `jalr` as a nested call through the register), every callee a
nested guest call. Exact by construction and checked
(`DNTTK_NATIVE_CTL_CHECK=1`: 891 calls exact, 0 diverged, 109 skipped at an
interrupt; the negative control `DNTTK_NATIVE_CTL_FAULT=1` diverged on 1,279
of 1,279). It runs at the baseline's rate (19.1 against 19.4).

Emulated cycles per awake enemy per update (`DNTTK_NATIVE_CTL_PROFILE=1`, 12
fighting):

| Part | Cycles |
| --- | --- |
| animation runner `0x8005a210` | 24,100 |
| - skeleton blend `0x80059004`, four channels | 7,000 + 2,400 + 2,300 + 2,200 |
| - clip handler `0x80065904` (per-frame table) | 2,900 |
| - `0x800598f0` | 2,500 |
| object gather `0x80077c00` (`0x80076f30` over the room and its neighbours' `+0x4c` lists, a rotated box test per object, a list node per hit) | 21,400 |
| brain `0x800a87cc` | 15,300 |
| turn, head and torso aim `0x80066130` | 3,500 |
| floor height `0x8005b85c` | 1,900 |
| floor and room `0x8005d358` | 1,000 |
| the rest | under 1,000 |
| **the controller** | **about 68,700** |

- A fighter costs about 140,000 emulated cycles an update in all: the
  controller, then drawing and posing a moving body and its shots (the native
  pose, hit test and renderer bill the original's cycles).
- With an empty scene's work at about 1 field, 4-5 fighters fit under the
  2-field line at 150%.

### 5.4 Controller cadence (tried, not kept)

Developer cadence: the 4 nearest awake enemies every update, the others every
k updates, staggered, with the frame step scaled by k for the call (the
brain's timers count `0x800d21fc`).
- 12 fighting, k 2: 17.4 updates a second (19.4 without); 20 fighting: k 2
  15.6, k 3 11.7. A run with a scaled step does more work.
- Unscaled (enemies at half speed, lab): 20.0. Half the controllers' work
  does not bring an update under 2 fields.
- Removed from the source.

### 5.5 The decision (user, 2026-12-01)

Two routes were put to the user:
- **A.** Native code keeps billing the original's emulated cycles (exact PSX
  timing); more fighters only by having distant enemies do different, less
  work.
- **B.** Native code stops billing those cycles in horde mode (more fighters,
  PSX timing changed).

The user chose A and to keep CPU SPEED at 150%. The target is 6-8 enemies
fighting at once at 30 updates a second.

### 5.6 A real crowd, and the player's 4:3 picture

**A real crowd** (horde mode on at the load: `DNTTK_HORDE=1`, or console
`horde on` then `goto`; `spawn enemy 57 100` created 100, 115 live). The
game's step overstates the rate when the game runs in slow motion; real-time
updates a second are the step times the video frames shown over 60:

| Fighting | Game step | Video frames a second | Real updates a second |
| --- | --- | --- | --- |
| 6 | 12.6 | 51 | about 10.7 |
| 1 | 19.2-19.4 | 35.5-38.1 | 11.4-12.3 |
| 1, stand-in cycles not charged | 30.0 | 22 | about 11 |

- A real crowd of 100 is limited by the host: the emulation thread cannot
  keep the emulated clock at real time, so the game slows down. Drawing the
  crowd (about 100 stand-ins through the near clip) is the cost; this is
  D17BF8A's ground (the host-only stand-in draw, the GPU stage).

**The user's session (2026-12-01).** `horde on`, `goto 9 room 25`, `spawn
enemy 57 100`: 100 created, live 115 of 1,024; dozens killed. The picture
turned to a 4:3 image while the crowd was in view. The log: the 180 Hz redraw
workers' jobs overflowed (`"failed":536,"overflows":532`), queued up (job age
about 40 ms) and redraw-only turned off again and again ("workers behind, 45-72
presents without a redraw"). An overflow is a redraw whose GP0 stream passes
the job's 1,048,576 words (`RW_OUT_WORDS`, `render_worker.c`; host vertices
take ten words): about 100 drawn enemies pass it. Reproduced in the lab (100
created, 6 fighting: 16 overflows in 15 s). Not yet fixed: next in D17BF8A.

## 6. Next steps of D17BF8C

- **Waking by sound.** A gunshot flood over the room portals (Doom's
  `P_NoiseAlert`): enemies in the reached rooms wake, so a horde comes at Duke
  instead of standing until shot.
- **First, the crowd draw (D17BF8A):** the redraw stream overflow behind the
  4:3 picture, then the host cost of about 100 stand-ins.
- **6-8 fighting at 30 at 150% (route A).** About 20-35% less work per
  fighter: candidates from section 5.3 for fighters away from Duke are the
  object gather (21,400), the three overlay blend channels (about 7,000), head
  and torso aim (3,500) and a native brain in place of `0x800a87cc` (15,300).
  Each is a behaviour change, measured and shown to the user before it stays.
- **The real-display check** of each step before it is handed over (note 588
  section 8).
