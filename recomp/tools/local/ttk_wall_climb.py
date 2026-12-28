#!/usr/bin/env python3
"""D35I2: Duke's wall climb at ladder pace (documentation note 232).

One climb for every climbable wall (the game's wall family, type flags & 0x700
== 0x100), user decision 2026-12-06: the same pace, look and clips everywhere.
The up cycle is the ladder's own two strokes 188 and 189 (legs, body, rhythm
and reach), posed in the wall's X frame by inverse kinematics:

- hands wide and a little high (HAND_W out from the center, HAND_UP higher
  than the ladder's), at the wall's depth (HAND_Z in front of the pelvis);
- knees flared out with the feet tucked in under them (FOOT_W), so each shin
  pushes down at an inward angle, as in the game's wall strokes 202/203;
- the feet at the wall's depth (FOOT_Z).

The cycle is sampled by distance climbed, not by time: KEYS keys spaced evenly
over the cycle's rise (the two strokes' root motion, CYCLE units). The host
(wall_climb.inc / wall_climb_pose.inc) advances a phase by the distance Duke
actually climbs and writes the pose between the two nearest keys, so the
gripping hand stays on the frame at any pace and the climb down is the same
cycle played backwards.

Duke-local frame: x right, y down, z ahead (toward the wall).

  python3 recomp/tools/local/ttk_wall_climb.py --render OUT_DIR   # behind and side GIFs of the cycle
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from np_lite import np  # numpy, or a small stand-in without it
import ttk_anim as t
import ttk_crouch_walk as cw

UP_CLIP = 71                  # host extra clip id (group 0xffff); wall_climb_up_clip in wall_climb_pose.inc
KEYS = 32                     # keys per cycle (wall_climb_keys)
STROKES = (188, 189)          # the ladder's climb strokes
WRITE_JOINTS = tuple(range(0, 17))   # pelvis, legs, chest, arms, head (attachments 20/21 untouched)
ARMS = ((2, 3, 4), (10, 11, 12), -1), ((5, 6, 7), (13, 14, 15), 1)    # records, ROT ids, side
LEGS = ((10, 11, 12, 13), (1, 2, 3), -1), ((14, 15, 16, 17), (5, 6, 7), 1)
RELEASE = 0.3                 # part of a stroke the released hand takes to join the clip's reach
GRIP = (-1, 1)                # the hand that holds on through each stroke (left, then right)
PARAMS = dict(hand_w=230.0, hand_z=70.0, hand_up=40.0, foot_w=95.0, foot_z=50.0, knee_out=0.95, elbow_down=0.5)


def fit13(q):
    q = [int(round(v)) for v in q]
    if q[3] < 0:
        q = [-v for v in q]
    if q[3] > 4095:
        s = 4095.0 / q[3]
        q = [int(round(v * s)) for v in q]
    return q


class Climb:
    def __init__(self, group):
        self.g = group if isinstance(group, t.Group) else t.Group(group)
        self.h = self.g.hierarchies[t.DUKE_HIERARCHY]
        self.strokes = [self._keys(a) for a in STROKES]
        self.rise = [-s[-1][2] for s in self.strokes]        # units each stroke climbs
        self.cycle = sum(self.rise)

    def _keys(self, anim):
        """(tick, quats, root y) per keyframe, quats carried through the clip."""
        c = self.g.tracks[anim][0]
        clip = self.g.clip(c)
        n = max(len(self.g.clip(x)['frames']) for x in self.g.tracks[anim] if x >= 0 and self.g.clip(x))
        q = {j: [0, 0, 0, 4096] for j in range(22)}
        out, tick, y = [], 0, 0
        for k in range(n):
            qq, roots = self.g.animation_quats(anim, k)
            q.update(qq)
            if 0 in roots:
                y = roots[0][1]
            out.append((tick, dict(q), y))
            tick += max(1, clip['frames'][min(k, len(clip['frames']) - 1)]['ticks'])
        return out

    def raw(self, d):
        """Quats and root y at distance d (0 <= d < cycle) into the up cycle."""
        local = d % self.cycle
        for s, (keys, rise) in enumerate(zip(self.strokes, self.rise)):
            if local >= rise and s < len(self.strokes) - 1:
                local -= rise
                continue
            # The pair of keys whose root heights bracket this height.
            for i in range(len(keys) - 1):
                y0, y1 = -keys[i][2], -keys[i + 1][2]
                if local <= y1 or i == len(keys) - 2:
                    w = 0.0 if y1 == y0 else min(max((local - y0) / (y1 - y0), 0.0), 1.0)
                    q0, q1 = keys[i][1], keys[i + 1][1]
                    return {j: list(t.slerp(q0[j], q1[j], w)) for j in q0}, -(d % self.cycle)
        raise AssertionError('unreachable')

    def stroke_at(self, d):
        """(stroke index, distance where it starts) for distance d into the cycle."""
        local, start = d % self.cycle, 0.0
        for s, rise in enumerate(self.rise):
            if local < start + rise or s == len(self.rise) - 1:
                return s, start
            start += rise
        return len(self.rise) - 1, start

    def stroke_start(self, s):
        return sum(self.rise[:s])

    def hand_y(self, recs, d):
        """The hand's height (cycle coordinates) in the clip at distance d."""
        q, y = self.raw(d)
        return self.mats(q, y)[recs[2]][1][1]

    def mats(self, q, y):
        return t.pose(self.h, q, root_position=(0, y, 0))

    def pose(self, d, params=None):
        """Q12 quaternions of the X-frame pose at distance d into the cycle."""
        p = {**PARAMS, **(params or {})}
        q, y = self.raw(d)
        m = self.mats(q, y)
        out = dict(q)
        pm, pt = m[0]
        for recs, rots, sx in LEGS:
            leg = cw.Leg(self.g, recs)
            ankle = m[recs[2]][1]
            target = np.array([sx * p['foot_w'], ankle[1], p['foot_z']])
            fwd = np.array([sx * p['knee_out'], 0.0, 1 - p['knee_out'] * 0.5])
            hip, knee, ank, _ = leg.solve(pm, pt, target, m[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(hip), cw.game_q(knee), cw.game_q(ank)
        m2 = self.mats(out, y)
        cm, ct = m2[1]
        # The gripping hand (left through the first stroke, right through the
        # second) is held exactly where it took hold; the ladder clip lets it
        # creep up 24-43 units a stroke.
        stroke, start = self.stroke_at(d)
        grip_side = GRIP[stroke]
        for recs, rots, sx in ARMS:
            arm = cw.Arm(self.g, recs)
            hand = m[recs[2]][1]
            hy = hand[1]
            if sx == grip_side:
                hy = self.hand_y(recs, start)
            else:
                # The other hand let go where it held through the stroke
                # before; its reach starts there and eases onto the clip's.
                prev = (stroke - 1) % len(self.rise)
                held = self.hand_y(recs, self.stroke_start(prev)) + (self.cycle if prev > stroke else 0.0)
                u = min(max((d % self.cycle - start) / (RELEASE * self.rise[stroke]), 0.0), 1.0)
                hy = held + (hy - held) * (u * u * (3 - 2 * u))
            target = np.array([sx * p['hand_w'], hy - p['hand_up'], p['hand_z']])
            fwd = np.array([sx * 0.8, p['elbow_down'], -0.3])
            sh, fo, ha, _ = arm.solve(cm, ct, target, m[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(sh), cw.game_q(fo), cw.game_q(ha)
        return {j: fit13(out[j]) for j in WRITE_JOINTS if j in out}


SHIMMY_CLIP = 72              # wall_climb_side_clip in wall_climb_pose.inc
SHIMMY = 240.0                # style A's step; the chosen style's step is wall_climb_side_cycle
REST = 198                    # the game's wall rest: body, head, hands' and feet's angles
# Four beats moving right (+x): lead hand, lead foot, trailing hand, trailing
# foot, each moving SHIMMY over its window (fractions of the cycle). Played
# backwards the same clip moves left, the left hand then leading.
BEATS = {'RH': (0.00, 0.40), 'RF': (0.15, 0.55), 'LH': (0.50, 0.90), 'LF': (0.65, 1.05)}
SIDE = dict(hand_w=230.0, hand_h=250.0, hand_z=70.0, foot_w=100.0, foot_h=400.0, foot_z=50.0,
            hand_arc=35.0, hand_lift=25.0, foot_lift=70.0, foot_arc=25.0)


# Shimmy styles (D35I2 options shown to the user): step per cycle, the beat
# windows, the easing of each move, body sway (pelvis roll toward the lead,
# degrees; the chest takes back chest_counter of it), the head's look along the
# way (degrees) and the size of the arcs. 'A' is the first build.
STYLES = {
    'A': dict(step=240.0, beats=BEATS, ease='smooth', sway=0.0, chest_counter=0.0, head=0.0, hand_w=230.0,
              hand_arc=35.0, hand_lift=25.0, foot_lift=70.0),
    'B': dict(step=320.0, beats=BEATS, ease='smooth', sway=7.0, chest_counter=0.3, head=10.0, hand_w=200.0,
              hand_arc=45.0, hand_lift=35.0, foot_lift=80.0),
    'C': dict(step=300.0, beats={'RH': (0.00, 0.55), 'RF': (0.12, 0.62), 'LH': (0.50, 1.05), 'LF': (0.62, 1.12)},
              ease='back', sway=9.0, chest_counter=0.5, head=18.0, hand_w=205.0, hand_arc=60.0, hand_lift=50.0,
              foot_lift=95.0, phase_lag=0.12),
    'D': dict(step=340.0, beats={'RH': (0.00, 0.60), 'RF': (0.30, 0.80), 'LH': (0.45, 1.05), 'LF': (0.78, 1.28)},
              ease='sine', sway=13.0, chest_counter=0.6, head=22.0, hand_w=190.0, hand_arc=70.0, hand_lift=60.0,
              foot_lift=110.0, phase_lag=0.2),
}
STYLE = 'D'                   # chosen by the user (2026-12-06): long sweeping reaches, legs catching up late


def _ease(u, kind='smooth'):
    if kind == 'sine':
        return 0.5 - 0.5 * math.cos(math.pi * u)
    if kind == 'back':       # a little past the hold, then settling onto it
        c1 = 0.9
        v = u - 1
        return 1 + (c1 + 1) * v ** 3 + c1 * v ** 2
    return u * u * (3 - 2 * u)


def _beat(t_cycles, a, b, kind='smooth'):
    """(completed moves, progress 0..1 of the current one, arc 0..1) at time t_cycles."""
    k = math.floor(t_cycles - a)
    f = (t_cycles - a) - k
    span = b - a
    if f < span:
        return k, _ease(f / span, kind), math.sin(math.pi * f / span)
    return k, 1.0, 0.0


def _beat_offset(a, b, kind='smooth', n=400):
    """Mean of (moves made - time) over a cycle: centers each limb on its rest spot."""
    total = 0.0
    for i in range(n):
        tc = i / n
        k, p, _ = _beat(tc, a, b, kind)
        total += k + p - tc
    return total / n


class Shimmy:
    def __init__(self, group, style=None):
        self.c = Climb(group)
        self.g, self.h = self.c.g, self.c.h
        self.st = STYLES[style or STYLE]
        q, _ = self.g.animation_quats(REST, 0)
        self.rest = {j: [0, 0, 0, 4096] for j in range(22)}
        self.rest.update(q)
        self.offset = {k: _beat_offset(*v, self.st['ease']) for k, v in self.st['beats'].items()}

    @property
    def step(self):
        return self.st['step']

    def pose(self, s, params=None):
        """Q12 quaternions at distance s moved right along the cycle (pelvis at x = s)."""
        st = self.st
        p = {**SIDE, **{k: st[k] for k in ('hand_w', 'hand_arc', 'hand_lift', 'foot_lift') if k in st}, **(params or {})}
        tc = s / st['step']
        q = dict(self.rest)
        out = dict(q)
        # Body sway: the pelvis rolls toward the lead side as the weight goes
        # over, the chest takes some of it back, the head looks along the way.
        lag = st.get('phase_lag', 0.0)
        roll = math.radians(st['sway']) * math.sin(2 * math.pi * (tc - lag))
        m0 = self.c.mats(q, 0)
        fwd_axis = np.array([0.0, 0.0, 1.0])
        pel = cw.axis_angle(fwd_axis, -roll) @ m0[0][0]
        out[0] = cw.game_q(pel)
        chest_w = cw.axis_angle(fwd_axis, roll * st['chest_counter']) @ pel @ t.quat_matrix(q[9])
        out[9] = cw.game_q(pel.T @ chest_w)
        head_w = cw.axis_angle(np.array([0.0, 1.0, 0.0]), -math.radians(st['head'])) @ chest_w @ t.quat_matrix(q[16])
        out[16] = cw.game_q(chest_w.T @ head_w)
        m = self.c.mats(out, 0)

        def limb(key, base):
            k, prog, arc = _beat(tc, *st['beats'][key], st['ease'])
            x = base + st['step'] * (k + prog - self.offset[key]) - s    # relative to the pelvis
            return x, arc

        pm, pt = m[0]
        for (recs, rots, sx), key in zip(LEGS, ('LF', 'RF')):
            x, arc = limb(key, sx * p['foot_w'])
            target = np.array([x, p['foot_h'] - p['foot_lift'] * arc, p['foot_z'] - p['foot_arc'] * arc])
            fwd = np.array([sx * PARAMS['knee_out'], 0.0, 1 - PARAMS['knee_out'] * 0.5])
            hip, knee, ank, _ = cw.Leg(self.g, recs).solve(pm, pt, target, m0[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(hip), cw.game_q(knee), cw.game_q(ank)
        m2 = self.c.mats(out, 0)
        cm, ct = m2[1]
        for (recs, rots, sx), key in zip(ARMS, ('LH', 'RH')):
            x, arc = limb(key, sx * p['hand_w'])
            target = np.array([x, -p['hand_h'] - p['hand_lift'] * arc, p['hand_z'] - p['hand_arc'] * arc])
            fwd = np.array([sx * 0.8, PARAMS['elbow_down'], -0.3])
            sh, fo, ha, _ = cw.Arm(self.g, recs).solve(cm, ct, target, m0[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(sh), cw.game_q(fo), cw.game_q(ha)
        return {j: fit13(out[j]) for j in WRITE_JOINTS if j in out}

    def world(self, s, q):
        """Joint matrices with the pelvis at x = s (for renders and checks)."""
        return t.pose(self.h, q, root_position=(s, 0, 0))

    def reach_error(self, n=96):
        """Largest distance any held or moving hand/foot misses its target over a cycle."""
        worst = 0.0
        for i in range(n):
            sd = i * self.step / n
            q = self.pose(sd)
            m = self.world(sd, q)
            # held limbs should not move: compare with the next sample
            q2 = self.pose(sd + self.step / n)
            m2 = self.world(sd + self.step / n, q2)
            for r, key in ((4, 'LH'), (7, 'RH'), (12, 'LF'), (16, 'RF')):
                a, b = self.st['beats'][key]
                f = ((sd / self.step) - a) % 1.0
                if f > (b - a) + 0.02 and f < 0.98:
                    worst = max(worst, float(np.linalg.norm(m2[r][1] - m[r][1])))
        return worst


def shimmy_frames(group, params=None, style=None):
    sh = Shimmy(group, style)
    fr = []
    for k in range(KEYS):
        q = sh.pose(k * sh.step / KEYS, params)
        fr.append(dict(events=0, ticks=cw.HOST_TICKS, commands=[dict(joint=j, q=q[j], flags=0) for j in sorted(q)]))
    return cw.host_frames(fr)


def frames(group, params=None):
    c = Climb(group)
    fr = []
    for k in range(KEYS):
        q = c.pose(k * c.cycle / KEYS, params)
        fr.append(dict(events=0, ticks=cw.HOST_TICKS, commands=[dict(joint=j, q=q[j], flags=0) for j in sorted(q)]))
    return cw.host_frames(fr)


def pack_entries(group):
    return [dict(group=0xffff, clip=UP_CLIP, source_sha256='00' * 32, frames=frames(group)),
            dict(group=0xffff, clip=SHIMMY_CLIP, source_sha256='00' * 32, frames=shimmy_frames(group))]


def render(group, out, fps=24, stroke_s=0.37):
    """Behind and side GIFs of two cycles at the in-play tempo (ladder pace)."""
    from PIL import Image
    c = Climb(group)
    out.mkdir(parents=True, exist_ok=True)
    pace = c.cycle / (2 * stroke_s)
    n = int(round(2 * c.cycle / pace * fps))
    for name, yaw in (('behind', 0.0), ('side', math.pi / 2)):
        ims = []
        for i in range(n):
            d = i * pace / fps
            q = c.pose(d)
            m = c.mats(q, -d)
            p = out / '_frame.png'
            t.render(c.g, c.h, m, p, size=(440, 300), yaw=yaw, pitch=0.12, distance=2700, center=(0, -d - 60, 0))
            ims.append(Image.open(p).convert('RGB'))
        ims[0].save(out / f'wall-climb-{name}.gif', save_all=True, append_images=ims[1:], duration=int(1000 / fps), loop=0)
        (out / '_frame.png').unlink()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--group', type=int, default=0)
    ap.add_argument('--render', type=Path)
    a = ap.parse_args()
    c = Climb(a.group)
    print(f'cycle {c.cycle:.0f} units (strokes {c.rise[0]:.0f} + {c.rise[1]:.0f}), {KEYS} keys')
    if a.render:
        render(a.group, a.render)
        print('rendered', a.render)


if __name__ == '__main__':
    main()
