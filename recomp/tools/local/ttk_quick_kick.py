#!/usr/bin/env python3
"""Duke's third-person quick kick: two styles, legs and pelvis (D12E1, D12E3).

The original third-person kicks (112-115) are full-body clips of about one
second. The quick kick keeps the arms, chest, head and weapon on the original
aim and plays a fast left-leg kick on the pelvis and legs only, at the
first-person quick kick's cadence (kick.inc, 450 ms).

D12E3 (user choice, 2026-12-23; notes 679 and 680) replaced the measured
roundhouse, whose boot landed toes down: its foot took the reference's full
world rotation over hips turned only 0.7 as far, and the ankle spun up to 88
degrees about the shin to make up the difference. Here the foot is set from the
shin by an up/down flex only, so its roll can come only from the hip and knee.

- clip 51, angled boot (most kicks): a front thrust with the hips turned about
  40 degrees, the boot tilted, toes up and inward;
- clip 52, big boot (now and then): a square front thrust, sole to the target,
  toes up.

- clip 53, kneeling boot (D12G, note 686): crouched, straight out at hip height,
  sole to the target. Pelvis and left leg only; tp_kick.inc keeps the right leg.

Each style is a short table of control poses in Duke's level axes (x right,
y down, z ahead), relative to the pelvis, interpolated by a monotone cubic at
the runtime's key times and solved with two-bone IK. The support ankle stays
planted where the standing idle 63 puts it and pivots with the hips. The first
and last keys are Duke's own standing pose. The pelvis height is never moved,
so the clips carry no root command; toes keep the live pose. The host
(tp_kick.inc) keeps the same key times (tp_kick_key_ms), picks the style and
checks the frame count.

  python3 recomp/tools/local/ttk_quick_kick.py --render OUT_DIR       # side/front/quarter/behind sheets per style
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from np_lite import np  # numpy, or a small stand-in without it
import ttk_anim as t
import ttk_crouch_walk as cw

IDLE = 63
WRITTEN = (0, 1, 2, 3, 5, 6, 7)      # pelvis, left hip/knee/ankle, right hip/knee/ankle (toes keep the live pose)
KICKING, SUPPORT = (10, 11, 12, 13), (14, 15, 16, 17)   # hip, knee, ankle, toe records: the left leg kicks
KEY_MS = (0, 40, 67, 92, 110, 125, 138, 150, 200, 283, 317, 350, 375, 400, 425, 450)   # tp_kick_key_ms in tp_kick.inc
MAX_REACH = 0.985                    # of the leg's length: never locked straight

# ms, hip turn to the right (deg), lean back (deg), kicking ankle from the
# pelvis, knee direction, ankle flex (deg, + toes toward the shin), support
# foot pivot (deg), weight of Duke's own standing pose.
REST = (0, 0, (-144, 470, -1), (0, -.1, 1), 0, 0, 1)
STYLES = {
    'angled': (51, (
        (0, *REST),
        (67, 16, 1, (-125, 350, -20), (.1, -.4, 1), 0, 14, .25),          # the foot leaves the floor
        (110, 28, 7, (-75, 165, 165), (.15, -1, .6), 12, 28, 0),          # chamber: knee high
        (138, 36, 12, (-35, 10, 375), (.55, -.8, .2), 10, 36, 0),
        (150, 40, 15, (-12, -52, 492), (.68, -.73, 0), 8, 40, 0),         # strike
        (200, 41, 16, (-8, -56, 496), (.7, -.71, 0), 8, 40, 0),
        (283, 40, 14, (-10, -42, 484), (.68, -.73, 0), 6, 40, 0),         # end of the hold
        (317, 34, 10, (-40, 65, 330), (.5, -.8, .3), 8, 34, 0),
        (350, 24, 6, (-80, 200, 190), (.2, -1, .6), 8, 24, 0),            # re-chamber
        (400, 9, 2, (-120, 390, 60), (.05, -.4, 1), 4, 9, .35),
        (450, *REST))),
    'boot': (52, (
        (0, *REST),
        (67, 6, 1, (-125, 350, -20), (0, -.4, 1), 0, 8, .25),
        (110, 9, 7, (-80, 165, 165), (-.1, -1, .5), 14, 15, 0),
        (138, 10, 12, (-35, 10, 375), (0, -1, .2), 14, 18, 0),
        (150, 11, 15, (-12, -62, 474), (0, -1, 0), 12, 20, 0),
        (200, 11, 16, (-10, -66, 478), (0, -1, 0), 12, 20, 0),
        (283, 11, 14, (-10, -50, 466), (0, -1, 0), 10, 20, 0),
        (317, 10, 10, (-40, 60, 330), (0, -1, .2), 12, 18, 0),
        (350, 8, 6, (-80, 200, 190), (-.05, -1, .5), 10, 14, 0),
        (400, 4, 2, (-120, 390, 60), (0, -.4, 1), 4, 6, .35),
        (450, *REST))),
}

# D12G: from the one-knee kneel (animation 178, the left foot in front): hip turn, lean,
# ankle from the pelvis, knee direction, flex, weight of the kneel's own left foot.
KNEEL, KNEEL_HEIGHT, LOW_CLIP = 178, 282, 53
LOW_REST = (0, 0, (0, 0, 0), (-.2, -.6, 1), 0, 0, 1)
LOW = (
    (0, *LOW_REST),
    (67, 8, 3, (-108, 190, 170), (-.35, -1, .6), 6, 0, .35),
    (110, 16, 8, (-74, 128, 262), (-.35, -1, .5), 12, 0, 0),          # chamber: the knee stays off the chest
    (138, 21, 9, (-32, 30, 385), (0, -1, .2), 12, 0, 0),
    (150, 24, 11, (-14, -6, 468), (.1, -1, 0), 10, 0, 0),             # strike
    (200, 25, 12, (-12, -10, 470), (.1, -1, 0), 10, 0, 0),
    (283, 24, 10, (-14, 0, 462), (.1, -1, 0), 8, 0, 0),
    (317, 18, 7, (-40, 50, 340), (0, -1, .2), 10, 0, 0),
    (350, 11, 5, (-80, 150, 265), (-.35, -1, .5), 8, 0, 0),
    (400, 4, 1, (-112, 215, 130), (-.15, -.8, .8), 3, 0, .5),
    (450, *LOW_REST))


def turn(axis, degrees):
    return cw.axis_angle(np.array(axis, float), math.radians(degrees)) if abs(degrees) > 1e-9 else np.eye(3)


def part_way(a, b, w):
    """Rotation from a (w = 0) to b (w = 1)."""
    u, _, vt = np.linalg.svd(a.T @ b)
    q = cw.quat_of(u @ vt)
    q = q if q[0] >= 0 else -q
    n = np.linalg.norm(q[1:])
    return a if n < 1e-9 else a @ cw.axis_angle(q[1:] / n, 2 * math.atan2(n, q[0]) * w)


def fit13(q):
    q = list(q)
    if q[3] < 0:
        q = [-v for v in q]
    if q[3] > 4095:
        s = 4095.0 / q[3]
        q = [int(round(v * s)) for v in q]
    return q


def control(table, ms):
    """The control values at ms: monotone cubic (Fritsch-Carlson), no overshoot."""
    ts = [k[0] for k in table]
    v = np.array([[k[1], k[2], *k[3], *k[4], k[5], k[6], k[7]] for k in table], float)
    h = np.array([[b - a] for a, b in zip(ts, ts[1:])], float)
    d = np.diff(v, axis=0) / h
    m = np.zeros_like(v)
    for i in range(1, len(ts) - 1):
        a, b = d[i - 1], d[i]
        w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]
        with np.errstate(divide='ignore', invalid='ignore'):
            m[i] = np.where(a * b > 0, (w1 + w2) / (w1 / a + w2 / b), 0)
    i = max(0, min(len(ts) - 2, int(np.searchsorted(ts, ms, 'right')) - 1))
    step = h[i][0]
    u = (ms - ts[i]) / step
    return ((2 * u ** 3 - 3 * u * u + 1) * v[i] + (u ** 3 - 2 * u * u + u) * step * m[i]
            + (3 * u * u - 2 * u ** 3) * v[i + 1] + (u ** 3 - u * u) * step * m[i + 1])


def key_pose(group, table, ms, idle_mats):
    v = control(table, ms)
    yaw, lean, ankle, knee, flex, pivot = v[0], v[1], v[2:5], v[5:8], v[8], v[9]
    n = min(1.0, max(0.0, v[10]))
    left, right = cw.Leg(group, KICKING), cw.Leg(group, SUPPORT)
    pelvis_t = idle_mats[0][1]
    pelvis_m = turn((1, 0, 0), lean) @ turn((0, 1, 0), yaw) @ idle_mats[0][0]
    target = (1 - n) * (ankle + pelvis_t) + n * idle_mats[KICKING[2]][1]
    hip = pelvis_m @ left.hip_offset + pelvis_t
    span, reach = target - hip, MAX_REACH * (np.linalg.norm(left.thigh) + np.linalg.norm(left.shin))
    if np.linalg.norm(span) > reach:
        target = hip + span * reach / np.linalg.norm(span)
    hl, kl, _, _ = left.solve(pelvis_m, pelvis_t, target, np.eye(3), knee / np.linalg.norm(knee))
    # The foot hangs on the shin (flex only) and eases to flat at the ends.
    shin_m = pelvis_m @ hl @ kl
    al = shin_m.T @ part_way(shin_m @ turn((1, 0, 0), flex), idle_mats[KICKING[2]][0], n)
    planted = turn((0, 1, 0), pivot)
    hr, kr, ar, _ = right.solve(pelvis_m, pelvis_t, idle_mats[SUPPORT[2]][1], planted @ idle_mats[SUPPORT[2]][0],
                                planted @ np.array([.1, 0.0, 1.0]))
    # The pelvis is the root record: its local rotation is its world rotation.
    q = {0: pelvis_m, 1: hl, 2: kl, 3: al, 5: hr, 6: kr, 7: ar}
    return {j: fit13(cw.game_q(q[j])) for j in WRITTEN}


def idle_pose(group):
    quats, _ = group.animation_quats(IDLE, 0)
    return quats, t.pose(group.hierarchies[t.DUKE_HIERARCHY], quats)


def key_poses(group, style):
    _, idle_mats = idle_pose(group)
    return [key_pose(group, STYLES[style][1], ms, idle_mats) for ms in KEY_MS]


def kneel_pose(group):
    quats, _ = group.animation_quats(KNEEL, 0)
    return quats, t.pose(group.hierarchies[t.DUKE_HIERARCHY], quats, root_position=(0, -KNEEL_HEIGHT, 0))


def low_pelvis(group, pelvis_m, kneel):
    """Where the pelvis goes so that the right hip joint, and with it the whole
    kneeling leg, stays where it is (tp_kick_low.inc does the same)."""
    hip = cw.Leg(group, SUPPORT).hip_offset
    return kneel[0][1] + kneel[0][0] @ hip - pelvis_m @ hip


def low_poses(group):
    """The kneeling boot at the key times: pelvis and left leg."""
    left, (_, kneel), out = cw.Leg(group, KICKING), kneel_pose(group), []
    for ms in KEY_MS:
        v = control(LOW, ms)
        n = min(1.0, max(0.0, v[10]))
        pelvis_m = turn((1, 0, 0), v[1]) @ turn((0, 1, 0), v[0]) @ kneel[0][0]
        pelvis_t = low_pelvis(group, pelvis_m, kneel)
        target = (1 - n) * (v[2:5] + pelvis_t) + n * kneel[KICKING[2]][1]
        pole = (1 - n) * v[5:8] / np.linalg.norm(v[5:8]) + n * np.array([-.15, -.4, 1])
        hip, knee, _, _ = left.solve(pelvis_m, pelvis_t, target, np.eye(3), pole / np.linalg.norm(pole))
        shin_m = pelvis_m @ hip @ knee
        ankle = shin_m.T @ part_way(shin_m @ turn((1, 0, 0), v[8]), kneel[KICKING[2]][0], n)
        out.append({j: fit13(cw.game_q(m)) for j, m in {0: pelvis_m, 1: hip, 2: knee, 3: ankle}.items()})
    return out


def frames(group, style):
    """Host extra-clip frames (ttk_crouch_walk.host_frames format, leading copy)."""
    fr = [dict(events=0, ticks=cw.HOST_TICKS, commands=[dict(joint=j, q=q[j], flags=0) for j in sorted(q)])
          for q in (low_poses(group) if style == 'low' else key_poses(group, style))]
    return cw.host_frames(fr)


def pack_entries(group):
    return [dict(group=0xffff, clip=clip, source_sha256='00' * 32, frames=frames(group, style))
            for style, (clip, _) in STYLES.items()]


def low_entries(group):
    return [dict(group=0xffff, clip=LOW_CLIP, source_sha256='00' * 32, frames=frames(group, 'low'))]


def render_sheets(group, out):
    from PIL import Image, ImageDraw
    out.mkdir(parents=True, exist_ok=True)
    h = group.hierarchies[t.DUKE_HIERARCHY]
    idle_q, _ = idle_pose(group)
    views = dict(side=-math.pi / 2, front=math.pi, quarter=-2.4, behind=0.0)
    cols, tile = 8, out / 'tile.png'
    for style in STYLES:
        poses = key_poses(group, style)
        for name, yaw in views.items():
            ims = []
            for q in poses:
                mats = t.pose(h, {**idle_q, **q})
                t.render(group, h, mats, tile, size=(400, 400), yaw=yaw, pitch=0.12, distance=2300.0,
                         center=np.array([0.0, -20.0, 150.0]))
                ims.append(Image.open(tile).copy())
            w, hh = ims[0].size
            sheet = Image.new('RGB', (w * cols, hh * ((len(ims) + cols - 1) // cols)))
            d = ImageDraw.Draw(sheet)
            for i, im in enumerate(ims):
                sheet.paste(im, ((i % cols) * w, (i // cols) * hh))
                d.text(((i % cols) * w + 4, (i // cols) * hh + 4), f'{KEY_MS[i]} ms', fill=(255, 255, 0))
            sheet.save(out / f'{style}-{name}.png')
            print(out / f'{style}-{name}.png')
    tile.unlink(missing_ok=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--group', type=int, default=0)
    ap.add_argument('--render', type=Path, help='write key-pose sheets here')
    a = ap.parse_args()
    group = t.Group(a.group)
    if a.render:
        render_sheets(group, a.render)
        return
    for e in pack_entries(group) + low_entries(group):
        for f in e['frames']:
            for c in f['commands']:
                t.encode_command(c)
        print(e['clip'], len(e['frames']), 'frames')


if __name__ == '__main__':
    main()
