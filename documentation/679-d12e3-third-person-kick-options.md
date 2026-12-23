# D12E3 - Third-person kick redesign: diagnosis and options

2026-12-23. **Chosen: A and B, mixed; built in [note 680](680-d12e3-two-kicks.md).** Research
only: no gameplay code, clip or build change. The user reported that the foot of
the third-person kick turns upside down and looks painful; a partly sideways kick
is acceptable, and the timing and play are right.

Interactive page (own stand-in figure, no game assets):
[third-person-kick-options.html](artifacts/third-person-kick-options.html).

## Cause (measured on Duke's skeleton, offline)

`ttk_quick_kick.py` (D12E1 revision 2) sets the kicking foot's world rotation
from the reference roundhouse in full (up to 151 degrees) but the pelvis at
`hip_turn` 0.7, and the ankle absorbs the difference. Nothing limits the
ankle's rotation about the shin.

| Kick | Toe direction at the strike | Worst ankle spin about the shin |
| --- | --- | --- |
| Quick kick (clip 51) | straight down (y +1.00) | 88 degrees |
| Original 112 / 113 / 114 / 115 | up or level | 5 / 4 / 13 / 5 degrees |
| Options A-E | up, tilted, sideways or ahead | 3-8 degrees |

Spin is relative to standing pose 63, at key poses. Q and the selected Boot share
clip 51 under KICK: QUICK, so one clip fixes both.

## Options

All use the left leg and the runtime's 16 key times, so only the clip data would
change; hits, step, pace, sound and the chest rule stay. The foot is set from the
shin (flex only), so its roll can come only from the hip and knee.

- **A Big boot:** square front thrust, sole to the target, toes up.
- **B Angled boot (recommended):** the same with the hips turned about 40
  degrees, the boot tilted.
- **C Side kick:** hips about 75 degrees, heel edge leads, boot on its side.
- **D Proper roundhouse:** swings in from the left, top of the boot, toes pointed.
- **E Snap kick:** higher and lighter, retracts from about 250 ms (the hit
  window runs to 333 ms).

From directly behind, Duke's body hides A and E at the strike; D reads best.
Spins were left out after the D12E review, flying kicks because they change
movement.

## Limits

- Poses were checked offline on the real model from the disc and on the stand-in
  figure, not in the running game.
- Commercial games' kicks are described from guides and developer posts (linked
  on the page); no official frame data.
- Local only: solver and key tables `recomp/analysis/d12e3/kicks.py`, real-model
  preview `kick-options.mp4`. `ttk_quick_kick.py --measure` calls `blender` on
  the PATH; a Flatpak Blender needs a wrapper.
