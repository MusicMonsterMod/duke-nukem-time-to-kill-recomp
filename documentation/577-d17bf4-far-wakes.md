# D17BF4 - far wakes: blasts, flames, kick, beam lock and auto aim

Modernized with Extended draw distance only. Vanilla and the `original` draw
distance are unchanged: every path below needs sleeping copies (D17BF), which
exist only there. Code: `recomp/src/ttk/far_hits.inc` (D17BF4 section),
`recomp/src/ttk/weapon_aim.cpp` (auto aim, beam lock), `kick.inc` and
`tp_kick.inc` (one call each), `enemy_reach.inc` (lab hold). Two new hooks,
`0x800A9BF8` and `0x800A9EE0` (one generated line each, codegen hash
`0xebce51ea` unchanged, savestates load).

D17BF1 woke a sleeping copy when one of Duke's projectiles passed it (rounds,
rockets). A blast or flames that reach a copy without their projectile
passing it, the kick, the energy beam's lock and AUTO AIM still treated
copies as empty air. This job closes those paths.

## 1. Blasts and flames

The radius damage `0x800a9bf8` (blasts) and the flame damage `0x800a9ee0`
share one shape:

- a0 the centre (an s32 x, y, z vector), a1 the radius, the source at sp+0x10;
- the centre's room (`0x8005d790`, room table `*0x800da454`, 0x58 bytes) and
  each neighbour through its portal list (+0x38, count byte +0x30, 0x24-byte
  entries, room +0xe, entries with flag 2 skipped);
- in each room both actor lists (+0x48, +0x4c) are walked
  (`0x800a9534` for blasts, `0x800a9d98` for flames) and each actor is tested
  by `0x800a9390`: `|actor+4 - centre|^2 < radius^2 + R^2`, R the actor's own
  size (the largest sphere of its list +0x44, or its model's +0x12; types
  with flag 0x2000 hold a part list there). A blast also needs a clear line
  from the centre to the actor: `0x80060980(centre, actor+4, ...)`, non-zero
  when blocked. Flames have no line test.
- The hit goes through the type's handler table `0x800c5ecc`.

Callers (return addresses, from the code; `0x8009c67c` and `0x8003d1b4` seen in the lab):

| Routine | Caller | Source |
| --- | --- | --- |
| blast | `0x8009c67c` (explosion object, +0x50) | Duke for his rockets (radius 3328) |
| blast | `0x80096c9c` (an exploding object, e.g. a barrel) | the object itself |
| flame | `0x8003d1b4`, `0x8004a6d8` (Duke's code) | Duke (radius 114 rising with the stream) |
| flame | `0x800701c0` (the flame projectile mover) | projectile +0x10 |

At either entry, before the walk, every copy inside the same reach (R read
from the stand-in the same way) is made real with the spawner's creation
`0x80098f3c`, as D17BF1 does; for a blast only when the game's own line test
`0x80060980`, called with the blast's own arguments, reports a clear line. The
walk that follows then meets the new enemy and hurts it through its own
handler. Sources: Duke, Duke's own projectiles, and an exploding object. Enemy
blasts and flames leave copies alone (`area_skipped`).

**Giving way inside a chained blast.** The list walkers (`0x8001c9f4` first,
`0x8001ca4c` next) keep only the current node as their cursor, so removing a
different enemy while an actor update or the spawner runs is safe. The blast
walk `0x800a9d98` however holds the next node across each hit, and a barrel
hit by a blast explodes inside that walk (`0x80096c94`). From that caller a
copy wakes only into a free slot, never by making another enemy give way
(`0x80098d70` unlinks it from its room list and the global list
`0x800c5694`).

## 2. Kick

The kick sphere `0x800a979c` (radius 96) starts with the same `0x800a9390`
reach test, then tests the model's box. Its copies wake just before each call,
with no line test (the sphere ignores walls): at the sphere's entry for the
original kick's own call (attacker Duke at sp+0x10), and in the host just
before the eye-view quick kick's and the third-person quick kick's sphere call
(`kick.inc`, `tp_kick.inc`; the host call runs with `guest_busy` set, so its
nested entry does nothing).

The size matters here. Type 95's bounding radius (+0x5a) is 1002, its sphere
radius 532. With the bounding radius a kick 627 units away woke the copy and
then missed it (the box test); with the game's own 532 (reach 541) only a
kick that reaches it wakes it.

## 3. AUTO AIM and the beam lock (`weapon_aim.cpp`)

- **AUTO AIM** (HITSCAN and EDUKE32): copies are candidates with the same
  cone, depth (more than 256, at most 16384), and screen tests as enemies,
  aimed at the body's middle (position minus the bounding radius). They are in
  none of the game's lists, so both traces (eye and muzzle) must reach the
  point, or end on a wall inside the copy's body; another actor in the way
  refuses it. The round then flies through the copy and D17BF1's path wake
  makes it real before the original sweep hits it.
- **Beam lock** (Energy Weapon, D22D): the beam damages only the actor in
  projectile +0x14, so a copy must be real at the shot. An auto aimed copy is
  woken at once and locked; without auto aim, the nearest copy whose body the
  beam's line (eye to the crosshair point) passes within 1.25 bounding radii,
  inside the beam's range (`0x800c3b58`, 6000 squared) and in clear view, is
  woken and locked when the crosshair holds no targetable actor.

How often this matters: the beam's 6000 and AUTO AIM's 16384 are inside the
spawn radius (about 25,500 in level 6), so a copy can only be that near Duke
when the enemy pool is full. A rocket's blast (3328) and the RPG's flight are
the far paths that matter most in play.

## 4. Tests (private copies, offscreen)

Lab: UI slot 1 (level 9), room 25, row 18 (type 95) down a corridor; the
original radius squared `0x800dd9e0` set to 1000^2 as in D17BF1 so live enemies
can give way. `farhits hold 18` (developer, new) keeps that row asleep
against the spawner so Duke can stand near its copy. Scripts:
`recomp/analysis/d17bf4/` (local).

| Path | Setup | Result |
| --- | --- | --- |
| blast | rocket at the corridor wall 2,659 from the copy, its flight never near it (`tests` 0) | woke by the blast entry (reach 3,370), the blast killed it |
| flame | flamethrower from 2,438 | woke when the stream reached 411 (reach 555), burned down |
| kick | quick kick at 129-330 (third person, eye view) | woke (reach 541) and hurt, 5000 -> 3500 / 3250 |
| kick | quick kick at 627 | no wake (before the size fix: a wake and a miss) |
| beam | beam tap from 5,695, AUTO AIM off | woke and locked, 5000 -> 2876, killed by later taps |
| beam | EDUKE32 aimed 4 degrees off | auto aimed copy woken and locked, 5000 -> 2876 -> 752 |
| AUTO AIM | HITSCAN, Desert Eagle 4 degrees off | aimed at the copy (`aim_copies` 1), woke and hit, 5000 -> 4063 -> 2189 |
| AUTO AIM off | the same shot | the round grazed type 95's generous path reach: woken unhurt (D17BF1's near-miss rule) |

Native: `ttk-controls-test` 175 groups (new D17BF4 group: both entries
registered; without copies, and in Vanilla, they change no register, stack
argument or RAM, for Duke, enemy and chained sources), `ttk-aim-test`,
`ttk-near-test`, `ttk-input-test`; Python 294 OK.

## 5. Debug and developer

- Debug JSON `far_hits`: `blasts`, `flames`, `kicks` (calls with copies
  present), `blast_wakes`, `flame_wakes`, `kick_wakes`, `area_near`,
  `area_blocked` (blast line refused), `area_skipped` (enemy sources),
  `aim_copies`, `beam_wakes`, `beam_fail`.
- `DNTTK_FAR_TRACE=1`: each blast and flame call (caller, source, radius,
  centre) and each copy in reach, with the nearest copy per call.
- Console `farhits hold N|off` (developer, session only): the spawner never
  creates row N; only a far hit wakes it.
- `DNTTK_FAR_WAKE=0` and `farhits off` turn every far wake off, as before.

## 6. Accepted, and not done

User, 2026-11-29: "lock it in and close it out".


- The chained-barrel path (`0x80096c9c`) and enemy sources were not seen in
  the lab; both follow from the caller and source checks above.
- The original walk reaches only the centre's room and its direct
  neighbours. A copy inside the reach but in a room farther along wakes
  unhurt (an ordinary dormant enemy, as after a near miss); the walk does
  not reach it.
- Frame cost: each blast or flame entry costs the code checks plus one pass
  over at most 48 copies, a guest line test only for a copy in reach. Not
  measured at 180 Hz.
