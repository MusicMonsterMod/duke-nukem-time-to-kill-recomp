#!/usr/bin/env python3
"""D08AL: Duke's faster walks and his compact jump (documentation note 726).

Two walks (WALK: BRISK and SOURCE) in four directions, and the poses of the
SOURCE jump with its landing, all solved here on Duke's own skeleton with
two-bone inverse kinematics; no captured or third-party motion. The skeleton,
his boots' soles and his stance are read from the owned disc.

A walk is one whole cycle of two steps in KEYS frames. The left boot lands at
phase 0, the right one at 0.5, and a planted boot moves back by exactly the
distance he travels, so the host goes through it by distance (walk_look.inc)
and the boots do not slide. A jump pose belongs to s, the vertical speed over
the takeoff speed: 1 at takeoff, 0 at the top, -1 at the takeoff height again,
-2 in a long fall. The landing goes by time. Neither moves him: height,
distance and time of a jump stay the game's own.

The clips go into ttk-anim.pack (ttk_crouch_walk.py) as host-only entries,
group HOST_GROUP: anim_override.cpp keeps them in our memory and never in the
game's tables. Every number to tune is in WALKS to HEIGHTS, JUMPS and LANDING.

  python3 recomp/tools/local/ttk_walks.py OUT.pack    # these clips alone, to try with DNTTK_ANIM_PACK
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from np_lite import np  # numpy, or a small stand-in without it
import ttk_anim as t
import ttk_crouch_walk as cw
from ttk_crouch_walk import rot_x, rot_y, rot_z, game_q

HOST_GROUP = 0xfffe
KEYS = 48
ROOT_SCALE = 8            # the pack's root is in eighths of a unit
# ------------------------------------------------------------------- tuning
# cycle: units he travels in two steps. stance: a boot's share of it on the
# floor; ahead: how much of its path there lies ahead of the hips. heel, push:
# degrees the boot is pitched at landing and at leaving, the heel rising from
# pushat of the stance on. lift, liftat: how high it swings, and when; swp, swat:
# how far the toe trails behind the folding shin, and when; zs: how much
# earlier than evenly it comes ahead. H, bob, bobat: the pelvis over the floor,
# its rise and when it is highest (middle of the stance: a walk; between two
# steps: a jog). sway: to the side. lean, chest, head: forward pitch in degrees.
# yaw, roll, turn: how far hips turn and drop and the shoulders turn against
# them. arm, handup: how far a fist swings and rises; hand: its place out from,
# below and ahead of the shoulder. width: the boots' distance over the hips'.
# The leg's angles were tuned to averages published for people walking (Fukuchi
# et al. 2018, PeerJ) and running (Fukuchi et al. 2017, PeerJ); none of their
# data is here.
WALKS = {
    'brisk': dict(cycle=1070, stance=.563, ahead=.36258, heel=23.7938, push=53.9422, pushat=.64321, lift=51.1856, liftat=.2,
                  swp=31.9816, swat=.2, zs=-40.5439, H=525.949, bob=19.7135, bobat=.25442, sway=10, lean=5, chest=6, head=1.5,
                  yaw=8, roll=3, turn=8, arm=88, handup=26, hand=(20, 186, 40), width=1.45),
    'source': dict(cycle=1400, stance=.357, ahead=.36, heel=24, push=46.4128, pushat=.3, lift=126.8725, liftat=.466374,
                   swp=62.8405, swat=.354772, zs=-160, H=530.68, bob=16.0259, bobat=.34, sway=5, lean=6, chest=10, head=2,
                   yaw=8, roll=2.6, turn=11, arm=92, handup=34, hand=(16, 118, 78), width=1.15),
}
# The other ways: shares of the walk ahead, then fixed values. face: how far the
# boots turn toward the side he goes (the hips .72 of it); gap: between them.
BACK = dict(cycle=.82, push=.55, heel=.35, swp=.35, zs=0, lift=.8, chest=.4, arm=.55), dict(ahead=.46, lean=1)
SIDE = dict(push=.7, heel=.5, swp=.7, zs=.6, arm=.45), dict(width=1.25)
SIDES = {'brisk': dict(cycle=856, face=42, gap=26), 'source': dict(cycle=1148, face=48, gap=24)}
# The pelvis as high as the planted leg can reach (REACH at most of its 485).
HEIGHTS = {('brisk', 'back'): 513.895, ('brisk', 'right'): 526.949, ('brisk', 'left'): 526.949,
           ('source', 'back'): 514.015, ('source', 'right'): 523.783, ('source', 'left'): 528.593}
REACH = 482.0
TOE_OUT = 5.0
# The jump, a row a key: s | leading leg: ahead, sole under the pelvis, toe
# down | trailing leg, the same | boots apart | pelvis pitch, yaw to the
# leading leg, roll | chest pitch, yaw | head pitch | left fist, right fist:
# out, down, ahead of the shoulder.
COLUMNS = 'zl Dl pl zt Dt pt w pelvis yaw roll chest cyaw head lo ld lf ro rd rf'.split()
STAND = (
    (1.0, -10, 503, 4, -22, 503, 8, 3.8, 4, 0, 0, 8, 0, 3, 10, 172, 80, 10, 176, 74),
    (.80, -22, 580, 30, -46, 585, 36, 3.4, 1, 1, 1, 4, 0, 0, 10, 130, 120, 12, 136, 112),
    (.50, 46, 462, 28, -46, 512, 48, 3.0, -1, 4, 2, 6, 0, 2, 6, 114, 140, 8, 124, 132),
    (.08, 82, 388, 10, -56, 432, 36, 2.9, -3, 5, 2, 10, -1, 5, 4, 126, 138, 6, 136, 128),
    (-.35, 72, 414, 4, -40, 440, 28, 3.1, -1, 4, 1, 10, -1, 7, 12, 134, 124, 14, 142, 114),
    (-.75, 34, 474, 8, -18, 484, 16, 3.5, 2, 2, 0, 8, 0, 7, 22, 138, 108, 24, 144, 100),
    (-1.0, 8, 498, 10, -10, 500, 11, 3.9, 4, 1, 0, 8, 0, 7, 26, 136, 104, 28, 142, 96),
    (-2.0, 58, 496, 10, -60, 488, 24, 4.2, 6, 5, 0, 12, -2, 9, 48, 112, 100, 50, 120, 92))
RUN = (
    (1.0, 96, 372, 10, -206, 474, 46, 1.4, 8, 6, 2, 11, -5, 3, -2, 150, 104, -2, 154, 96),
    (.84, 122, 350, 12, -204, 508, 58, 1.4, 7, 7, 3, 10, -5, 3, 0, 130, 128, 0, 136, 118),
    (.45, 110, 352, 10, -146, 428, 54, 1.4, 4, 6, 3, 9, -3, 4, 2, 122, 136, 4, 130, 126),
    (.00, 90, 374, 6, -96, 392, 42, 1.5, 3, 5, 2, 9, -2, 5, 4, 128, 132, 6, 136, 122),
    (-.45, 102, 418, 0, -84, 404, 34, 1.5, 4, 4, 1, 10, -2, 6, 10, 136, 120, 12, 144, 110),
    (-.80, 140, 466, -4, -92, 418, 34, 1.5, 6, 5, 1, 10, -3, 6, 14, 140, 110, 16, 146, 102),
    (-1.0, 158, 488, -5, -104, 424, 38, 1.5, 7, 5, 1, 10, -3, 6, 14, 140, 108, 16, 146, 100),
    (-2.0, 92, 480, 4, -62, 462, 26, 1.8, 6, 4, 0, 11, -2, 8, 34, 122, 100, 36, 130, 92))
JUMPS = {'stand': STAND, 'run': RUN}
FLIGHT = [1 - 3 * k / 60 for k in range(61)]
# The landing: seconds to its last key, how far the pelvis sinks at the speed
# of a standing jump's landing, when it is lowest and when it is gone.
LANDING = dict(keys=19, seconds=.3, sink=74, lowest=.068, over=.27)
LAND_SPEEDS = (1.0, 2.0)  # landing speeds over the standing jump's takeoff, a clip each
REST = 503.0              # his pelvis over the floor in the stance, and over his root in flight
IDLE_ROW = dict(zl=0, Dl=503, pl=0, zt=0, Dt=503, pt=0, w=4.0, pelvis=0, yaw=0, roll=0, chest=2, cyaw=0, head=2,
                lo=77, ld=222, lf=18, ro=77, rd=222, rf=27)
# ---------------------------------------------------------------- clip numbers
WAYS = {'ahead': 1, 'back': 2, 'right': 3, 'left': 4}            # walks.h WalkWay
WALK_CLIPS = {'brisk': 100, 'source': 110}                       # + the way
JUMP_CLIPS = {'stand': 120, 'run': 122}                          # + 1 when the right leg leads
LAND_CLIP = 126                                                  # + 1 as above, + 2 for the fast landing
IDENTITY = (0, 0, 0, 4096)


def smooth(u):
    u = min(max(u, 0.0), 1.0)
    return u * u * (3 - 2 * u)


class _Exact:
    """The bend that spans a distance, in closed form: |a + R(bend) b| = d."""
    BEND = 1

    def knee_local(self, d):
        a, b = [float(v) for v in self.thigh], [float(v) for v in self.shin]
        flat = a[1] * b[1] + a[2] * b[2]
        cross = a[1] * b[2] - a[2] * b[1]            # quat_matrix turns z to y for a positive bend
        want = (d * d - sum(v * v for v in a) - sum(v * v for v in b)) / 2 - a[0] * b[0]
        size, top = math.hypot(flat, cross), math.atan2(cross, flat)
        theta = top + self.BEND * math.acos(min(max(want / size, -1.0), 1.0))
        theta = max(theta, 0.0) if self.BEND > 0 else min(theta, 0.0)
        return t.quat_matrix([math.sin(theta / 2) * 4096, 0, 0, math.cos(theta / 2) * 4096])


class Leg(_Exact, cw.Leg):
    pass


class Arm(_Exact, cw.Arm):
    BEND = -1


class Body:
    """Duke's skeleton, his stance and the soles of his boots."""
    def __init__(self, group):
        h = self.h = group.hierarchies[t.DUKE_HIERARCHY]
        joints = h['joints']
        self.stance, roots = group.animation_quats(cw.IDLE, 0)
        at = t.pose(h, self.stance, root_position=t.root_position(h, roots))
        self.legs, self.arms = [Leg(group, r) for r in cw.LEGS], [Arm(group, r) for r in cw.ARMS]
        self.torso = np.array(joints[1]['offset'], float)
        self.level = [at[leg.records[2]][0] for leg in self.legs]
        self.sole, self.round = [], []
        for i, leg in enumerate(self.legs):
            toe = t.quat_matrix(self.stance.get(leg.rot[3], (0, 0, 0, 4095)))
            points = [np.array(v, float) for v in group.model(joints[leg.records[2]]['model'])['vertices']]
            points += [toe @ np.array(v, float) + leg.toe for v in group.model(joints[leg.records[3]]['model'])['vertices']]
            flat = [self.level[i] @ v for v in points]
            front, rear = max(v[2] for v in flat) - 30, min(v[2] for v in flat) + 30
            pick = lambda ok: points[max((k for k in range(len(flat)) if ok(flat[k][2])), key=lambda k: flat[k][1])]
            self.sole.append((points, pick(lambda z: z > front), pick(lambda z: z < rear)))
            self.round.append(self._rounding(i, rot_y(-6.0 if i == 0 else 6.0) @ self.level[i]))

    def _heights(self, i, foot):
        """How far under the ankle each point of the boot is."""
        row = [float(foot[1][k]) for k in range(3)]
        return [row[0] * float(v[0]) + row[1] * float(v[1]) + row[2] * float(v[2]) for v in self.sole[i][0]]

    def _rounding(self, i, foot):
        y = self._heights(i, foot)
        top = max(y)
        return sum(math.exp((v - top) / 10) for v in y)

    def _bend(self, i, hips, at, ankle, foot, facing):
        leg = self.legs[i]
        self.reach = float(np.linalg.norm(ankle - (hips @ leg.hip_offset + at)))
        hip, knee, turn, _ = leg.solve(hips, at, ankle, foot, facing @ np.array([0.0, 0.0, 1.0]))
        return {leg.rot[0]: game_q(hip), leg.rot[1]: game_q(knee), leg.rot[2]: game_q(turn),
                leg.rot[3]: list(self.stance.get(leg.rot[3], (0, 0, 0, 4095)))}

    def step(self, i, hips, at, ahead, side, lift, pitch, yaw):
        """A leg whose boot stands `ahead` and `side` of the hips' middle, `lift` over the floor."""
        facing = rot_y(yaw + (-TOE_OUT if i == 0 else TOE_OUT))
        level = facing @ self.level[i]
        foot = facing @ rot_x(pitch) @ facing.T @ level
        _, toe, heel = self.sole[i]
        rolled = toe if pitch > 0 else heel              # it rolls about its toe or its heel
        d = foot @ rolled - level @ rolled
        under = max(cw.ANKLE_HEIGHT if abs(pitch) < .5 else 0.0, max(self._heights(i, foot)) + 1)
        return self._bend(i, hips, at, np.array([side - d[0], -under - lift, ahead - d[2]]), foot, facing)

    def hang(self, i, hips, at, ahead, under, side, pitch, soft):
        """A leg in the air: its lowest point `under` the pelvis' rest height. soft 1 rounds the boot, so
        that nothing kinks while it rolls through level; 0 is its exact lowest point, for a boot on the floor."""
        facing = rot_y(-6.0 if i == 0 else 6.0)
        level = facing @ self.level[i]
        foot = facing @ rot_x(pitch) @ facing.T @ level
        toe = self.sole[i][1]
        d = foot @ toe - level @ toe
        top = max(self._heights(i, foot)) + soft * (8 + 10 * math.log(self._rounding(i, foot) / self.round[i]))
        return self._bend(i, hips, at, np.array([side - d[0], under - top - 1 + float(at[1]), ahead - d[2]]), foot, facing)

    def upper(self, hips, at, chest, head, fists, wrists):
        middle = hips @ self.torso + at
        q = {9: game_q(hips.T @ chest), 16: game_q(chest.T @ head)}
        for i, arm in enumerate(self.arms):
            out = -1 if i == 0 else 1
            fist = chest @ arm.hip_offset + middle + np.array([out * fists[i][0], fists[i][1], fists[i][2]])
            shoulder, elbow, _, _ = arm.solve(chest, middle, fist, np.eye(3), np.array([out * .45, .75, -.55]))
            q.update({arm.rot[0]: game_q(shoulder), arm.rot[1]: game_q(elbow), arm.rot[2]: game_q(rot_x(wrists[i]))})
        return q


def boot_path(phase, p):
    """(ahead, lift, pitch) of a boot at its own phase; on the floor exactly his travel."""
    c, s, phase = p['cycle'], p['stance'], phase % 1.0
    if phase < s:
        u = phase / s
        return (c * (s * p['ahead'] - phase), 0.0,
                -p['heel'] * (1 - min(u / .2, 1)) ** 2 + p['push'] * smooth((u - p['pushat']) / (1 - p['pushat'])) ** 1.3)
    u = (phase - s) / (1 - s)
    pace, start, end = -c * (1 - s), c * (s * p['ahead'] - s), c * s * p['ahead']
    ahead = ((2 * u ** 3 - 3 * u * u + 1) * start + (u ** 3 - 2 * u * u + u) * pace + (3 * u * u - 2 * u ** 3) * end
             + (u ** 3 - u * u) * pace + p['zs'] * math.sin(math.pi * u) ** 2)
    top = p['liftat']
    rise = 1.35 * max(top / (1 - top), .35) + .35
    lift = p['lift'] * u ** rise * (1 - u) ** 1.45 / (top ** rise * (1 - top) ** 1.45)
    trail = p['swp'] * math.sin(math.pi * u ** (math.log(.5) / math.log(p['swat']))) ** 2
    return ahead, lift, p['push'] * (1 - smooth(u / .8)) + trail - p['heel'] * smooth((u - .55) / .45)


def walk_params(name, way='ahead'):
    p = dict(WALKS[name], face=0, gap=0)
    share, fixed = {'ahead': ({}, {}), 'back': BACK}.get(way, SIDE)
    p.update({k: p[k] * v for k, v in share.items()})
    p.update(fixed)
    if way in ('left', 'right'):
        p.update(SIDES[name])
    p['H'] = HEIGHTS.get((name, way), p['H'])
    return p


def walk(body, name, way='ahead', keys=KEYS):
    """The frames of a walk: dict(q=ROT id -> Q12 quaternion, H=pelvis over the floor, x=pelvis to the side,
    reach=the longer leg's length from hip to ankle)."""
    p, side, out = walk_params(name, way), {'left': -1, 'right': 1}.get(way, 0), []
    tau, face = 2 * math.pi, side * p['face']
    for k in range(keys):
        g = (-k / keys) % 1.0 if way == 'back' else k / keys
        turn, middle = tau * g, tau * (g - p['stance'] / 2)     # middle 0: halfway through the left boot's stance
        H = p['H'] + p['bob'] * math.cos(2 * tau * (g - p['bobat']))
        roll, sway = p['roll'] * math.cos(middle), -p['sway'] * math.cos(middle)
        hips = rot_y(face * .72 - p['yaw'] * math.cos(turn)) @ rot_z(roll) @ rot_x(p['lean'])
        at, q, reach = np.array([sway, -H, 0.0]), {0: game_q(hips)}, 0.0
        for i, leg in enumerate(body.legs):
            ahead, lift, pitch = boot_path(g + i * .5, p)
            x = float(leg.hip_offset[0]) * p['width']
            if side:                                     # the boots pass on lines a little apart
                hip = hips @ leg.hip_offset
                x = float(hip[0]) * p['width'] + ahead * side
                ahead = float(hip[2]) * 1.2 + (1 if (i == 0) == (side > 0) else -1) * p['gap'] * .3
            q.update(body.step(i, hips, at, ahead, x, lift, pitch, face))
            reach = max(reach, body.reach)
        chest = rot_y(face * .22 + p['turn'] * math.cos(turn - .1)) @ rot_z(-roll * .45) @ rot_x(p['chest'] + 1.6 * math.cos(2 * middle + 1))
        fists = []
        for i in (0, 1):
            s = -math.cos(turn + i * math.pi - .12)
            s *= 1 - .18 * s                             # an arm goes back a little further than ahead
            beside, down, front = p['hand']
            fists.append((beside - 16 * max(s, 0), down - p['handup'] * s * (1 if s > 0 else .45), front + p['arm'] * s))
        wrists = (-8 - 4 * math.cos(turn), -8 + 4 * math.cos(turn))
        q.update(body.upper(hips, at, chest, rot_y(face * .05) @ rot_x(p['head']), fists, wrists))
        out.append(dict(q=q, H=H, x=sway, reach=reach))
    return out


def between(rows, s):
    """A row at s, by a monotone cubic (Fritsch and Carlson): no overshoot, one speed on both sides of a key."""
    rows = sorted(rows)
    xs = [r[0] for r in rows]
    s = min(max(s, xs[0]), xs[-1])
    i = max(k for k in range(len(xs) - 1) if xs[k] <= s)
    h = [b - a for a, b in zip(xs, xs[1:])]
    u, out = (s - xs[i]) / h[i], {}
    for c, name in enumerate(COLUMNS, 1):
        y = [r[c] for r in rows]
        d = [(b - a) / w for a, b, w in zip(y, y[1:], h)]
        m = [0.0] * len(y)
        for k in range(1, len(y) - 1):
            if d[k - 1] * d[k] > 0:
                a, b = 2 * h[k] + h[k - 1], h[k] + 2 * h[k - 1]
                m[k] = (a + b) / (a / d[k - 1] + b / d[k])
        m[0] = d[0]
        out[name] = ((1 + 2 * u) * (1 - u) ** 2 * y[i] + u * (1 - u) ** 2 * h[i] * m[i] + u * u * (3 - 2 * u) * y[i + 1]
                     + u * u * (u - 1) * h[i] * m[i + 1])
    return out


def jump_row(kind, s):
    p = between(JUMPS[kind], s)
    k, a = smooth((-.95 - s) / .8), -s * 4.7             # in a long fall legs and fists float, never in step
    for name, much, at in (('zl', 9, 0), ('zt', -10, .5), ('roll', 1.2, a * -.3), ('chest', 1.2, 1 - a * .2),
                           ('ld', 7, .3), ('rd', 7, 1.3), ('lo', 5, a * -.2), ('ro', 5, 2 - a * .2)):
        p[name] += k * much * math.sin(a + at)
    p['Dl'] -= k * 7 * (1 + math.sin(a + .8))
    p['Dt'] -= k * 7 * (1 + math.sin(a + 2.4))
    return p


def jump_pose(body, p, lead, H=REST, soft=1.0):
    m, at = -1 if lead else 1, np.array([0.0, -H, 0.0])  # yaw and roll are written for a leading left leg
    hips = rot_y(m * p['yaw']) @ rot_z(m * p['roll']) @ rot_x(p['pelvis'])
    q = {0: game_q(hips)}
    for i, leg in enumerate(body.legs):
        c = 'l' if i == lead else 't'
        q.update(body.hang(i, hips, at, p['z' + c], p['D' + c], float(leg.hip_offset[0]) * p['w'], p['p' + c], soft))
    chest = rot_y(m * p['cyaw']) @ rot_z(-m * p['roll'] * .4) @ rot_x(p['chest'])
    fists = [(p['lo'], p['ld'], p['lf']), (p['ro'], p['rd'], p['rf'])]
    q.update(body.upper(hips, at, chest, rot_x(p['head']), fists, (-8.0, -8.0)))
    return dict(q=q, H=H, x=0.0)


def land_pose(body, at, speed, lead):
    """The landing `at` seconds after touch-down: the boots stay where they came down, the pelvis sinks
    at the fall's own speed and comes back, and the body ends in his stance."""
    c, over = LANDING, LANDING['over'] * (1 + .35 * (speed - 1))
    x = at / (c['lowest'] * (1 + .25 * (speed - 1)))
    sink = c['sink'] * speed ** .9 * x * math.exp(1 - x) * (1 - smooth((at / over - .35) / .65))
    air, u, g, H, k = jump_row('stand', -speed), smooth(at / over), smooth(at / .05), REST - sink, sink / REST
    p = {n: air[n] * (1 - u) + IDLE_ROW[n] * u for n in COLUMNS}
    for leg in 'lt':
        p['z' + leg], p['p' + leg] = air['z' + leg], air['p' + leg] * (1 - g)
        p['D' + leg] = min(H * g + (1 - g) * (air['D' + leg] - sink), H)
    p['w'] = air['w']
    p['pelvis'] += k * 60
    p['chest'] += k * 95
    p['head'] += k * 20
    for hand in 'lr':
        p[hand + 'd'] += sink * .22
        p[hand + 'f'] -= sink * .1
    f, w = jump_pose(body, p, lead, H, 1 - g), smooth((at / over - .45) / .55)
    for j in f['q']:
        if not 1 <= j <= 8:
            f['q'][j] = [min(int(round(v)), 4095) for v in t.slerp(f['q'][j], body.stance.get(j, IDENTITY), w)]
    return f


def entry(clip, frames, cycle=0, lands=0):
    """A host-only pack entry: a margin frame first, then the frames. The margin's root holds the
    distance of a cycle and the thousandth of it at which the left boot lands."""
    def frame(q, root):
        return dict(events=0, ticks=cw.HOST_TICKS, commands=[dict(joint=0, root=root, flags=2)]
                    + [dict(joint=j, q=q[j], flags=0) for j in sorted(q) if j <= 16])
    rows = [frame(f['q'], [int(round(f['x'] * ROOT_SCALE)), int(round(f['H'] * ROOT_SCALE)), 0]) for f in frames]
    return dict(group=HOST_GROUP, clip=clip, source_sha256='00' * 32,
                frames=[frame(frames[0]['q'], [int(round(cycle)), int(round(lands * 1000)), 0])] + rows)


def pack_entries(group):
    body, out = Body(group), []
    for name, base in WALK_CLIPS.items():
        for way, k in WAYS.items():
            p = walk_params(name, way)              # backward the boots run the other way round
            out.append(entry(base + k, walk(body, name, way), p['cycle'], 1 - p['stance'] if way == 'back' else 0))
    for kind, base in JUMP_CLIPS.items():
        for lead in (0, 1):
            out.append(entry(base + lead, [jump_pose(body, jump_row(kind, s), lead) for s in FLIGHT]))
    times = [LANDING['seconds'] * k / (LANDING['keys'] - 1) for k in range(LANDING['keys'])]
    for n, speed in enumerate(LAND_SPEEDS):
        for lead in (0, 1):
            out.append(entry(LAND_CLIP + 2 * n + lead, [land_pose(body, at, speed, lead) for at in times]))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('output', type=Path)
    p.add_argument('--image', type=Path, default=t.DISC_PATH)
    p.add_argument('--exe', type=Path, default=t.EXE_PATH)
    a = p.parse_args()
    print(a.output, t.build_pack(pack_entries(t.Group(0, a.image, a.exe)), a.output))


if __name__ == '__main__':
    main()
