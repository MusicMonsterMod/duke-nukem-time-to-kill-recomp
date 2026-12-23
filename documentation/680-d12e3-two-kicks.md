# D12E3 - Third-person quick kick: angled boot and big boot

2026-12-23. **Done, user-accepted 2026-12-23.** The user chose options A and B of
[note 679](679-d12e3-third-person-kick-options.md), mixed, mostly the angled boot.

## What the player gets (Modernized, third person, KICK: QUICK)

- Most kicks are the **angled boot** (hips turned about 40 degrees, the boot
  tilted, toes up). About 1 in 10 is the **big boot** (square, sole to the target),
  never twice in a row.
- Jump kicks show the kick. Before, the airborne rule held the jump pose on joints
  1-3, the kicking left leg; it was left from the right-leg kick of D12E1
  revision 2. It now holds 5-7, the support leg.
- Unchanged: left leg, 450 ms, chain at 350 ms, hits at 133-333 ms, damage, reach,
  forward step, walking cap, sound, first person, KICK: ORIGINAL, Vanilla.

## Implementation

| Piece | Where |
| --- | --- |
| Clips 51 (angled) and 52 (big boot), solved from a control-pose table | `recomp/tools/local/ttk_quick_kick.py` |
| Style pick, from our own random sequence (the game's is never drawn) | `tp_kick_pick` in `recomp/src/ttk/tp_kick.inc` |
| One style only, developer | `DNTTK_TP_KICK_STYLE=angled` or `boot` |
| Debug: `clip`, `boots` | `ttk_input` > controls > fp > `tp_kick` |

The foot is set from the shin by an up/down flex, so the ankle cannot be wrung. The
measured roundhouse and its `--measure` option are gone from the tool.

## Evidence

- Offline (`recomp/tests/local/test_quick_kick.py`): ankle spin under 10 degrees at
  every key, toes up at the strike, support foot planted, strike at the hit point,
  key times and clip ids equal to the runtime's.
- In the game, offscreen, private copies: both styles seen from behind, the side and
  the front; 109 held kicks gave 11 big boots; kicks while running and in a jump;
  airborne kicking leg within 1 degree of the clip on both styles; a state saved with
  the old clips loads and kicks. Player saves and settings hash-checked unchanged.
- `ttk-controls-test`, `ttk-input-test`, `ttk-inventory-test` and the Python suite pass.

## Limits

- Look and feel are not yet judged by the user. The slowdown while kicking is D12F.
