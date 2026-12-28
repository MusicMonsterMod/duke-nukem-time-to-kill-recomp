#!/usr/bin/env python3
"""D22H10: Duke kneeling at HOLY TERROR's prayer benches (type 368), design study.

The original selects interaction class 12 for the bench and plays the crouch
transition 176 as its use pose: about half a second down and back up, the
crouch 178 shown for two frames. This tool builds candidate prayer poses on
Duke's own skeleton (two-bone IK from ttk_crouch_walk) and renders them beside
a stand-in for the bench, for the design artifact. Duke-local frame: x right,
y down, z ahead; floor y = 0. The bench (box 0: 406 wide, 210 deep, 470 tall)
stands with its near face at z = BENCH_FACE.

  python3 recomp/tools/local/ttk_prayer_kneel.py --render OUT_DIR [--pose A]
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from np_lite import np  # numpy, or a small stand-in without it
import ttk_anim as t
import ttk_crouch_walk as cw

IDLE, CROUCH = 63, 178
BENCH_W, BENCH_D, BENCH_H = 406.0, 210.0, 470.0
LEFT_LEG, RIGHT_LEG = (10, 11, 12, 13), (14, 15, 16, 17)
LEFT_ARM, RIGHT_ARM = (2, 3, 4), (5, 6, 7)

# Candidate poses. Distances in game units, angles in degrees.
POSES = {
    # A: both knees down at the kneeler, forearms on its cap, hands together,
    #    head bowed (a prie-dieu prayer).
    'A': dict(label='A - prie-dieu: both knees, hands on the cap', knees=2, pelvis=330, lean=14, sit=40,
              chest=6, head=30, hands='cap', face=120),
    # B: both knees, upright, hands clasped at the chest, head bowed.
    'B': dict(label='B - kneeling upright, hands clasped at the chest', knees=2, pelvis=335, lean=4, sit=30,
              chest=4, head=32, hands='chest', face=170),
    # C: one knee (the crouch's legs), head bowed, right hand on the cap.
    'C': dict(label='C - genuflect: one knee, hand on the cap', knees=1, pelvis=None, lean=10, sit=0,
              chest=12, head=28, hands='one', face=60),
}


def carried(group, anim, k=0):
    q = {j: [0, 0, 0, 4096] for j in range(22)}
    for i in range(k + 1):
        q.update(group.animation_quats(anim, i)[0])
    return q


def fit13(q):
    q = list(q)
    if q[3] < 0:
        q = [-v for v in q]
    if q[3] > 4095:
        s = 4095.0 / q[3]
        q = [int(round(v * s)) for v in q]
    return q


def world(h, q, root):
    return t.pose(h, q, root_position=root)


def rot_of(h, rec):
    return h['joints'][rec]['rot_id']


def build(group, p):
    """(quaternions by ROT id, root position) of a candidate pose."""
    h = group.hierarchies[t.DUKE_HIERARCHY]
    idle = carried(group, IDLE)
    q = dict(idle)
    crouch_root = None
    if p['knees'] == 1:
        crouch = carried(group, CROUCH)
        for r in LEFT_LEG + RIGHT_LEG + (0,):
            q[rot_of(h, r)] = crouch[rot_of(h, r)]
        # The crouch's root height, measured from its toes over the floor.
        m = world(h, q, (0, 0, 0))
        crouch_root = -max(m[13][1][1], m[17][1][1]) - 14
    # Pelvis: pitched forward by `lean`.
    def local(rot):
        return t.quat_matrix(q[rot])
    if p['knees'] == 2:
        q[0] = fit13(cw.game_q(cw.rot_x(p['lean']) @ local(0)))
    root = np.array([0.0, crouch_root if crouch_root is not None else -p['pelvis'], 0.0])
    # Chest and head.
    q[rot_of(h, 1)] = fit13(cw.game_q(local(rot_of(h, 1)) @ cw.rot_x(p['chest'])))
    q[rot_of(h, 9)] = fit13(cw.game_q(local(rot_of(h, 9)) @ cw.rot_x(p['head'])))
    m = world(h, q, root)
    pel_m, pel_t = m[0]
    fwd = pel_m @ np.array([0.0, 0.0, 1.0])
    if p['knees'] == 2:
        # Knees on the floor under the hips, shins lying back, tops of the feet down.
        for leg_recs, side in ((LEFT_LEG, -1), (RIGHT_LEG, 1)):
            leg = cw.Leg(group, leg_recs)
            hip = pel_m @ leg.hip_offset + pel_t
            knee = np.array([hip[0] + side * 12, -45.0, hip[2] + 20 - p['sit']])
            ankle = knee + np.array([side * 6, 8.0, -250.0])
            toe_dir = np.array([0.0, 0.25, -1.0])
            ankle_w = cw.align(leg.toe, toe_dir)
            hip_l, knee_l, ankle_l, _ = leg.solve(pel_m, pel_t, ankle, ankle_w, fwd)
            for rec, mat in zip(leg_recs[:3], (hip_l, knee_l, ankle_l)):
                q[rot_of(h, rec)] = fit13(cw.game_q(mat))
    m = world(h, q, root)
    chest_m, chest_t = m[1]
    face = p['face']
    targets = {}
    if p['hands'] == 'cap':
        targets = {LEFT_ARM: np.array([-26.0, -BENCH_H - 28, face + 25]), RIGHT_ARM: np.array([26.0, -BENCH_H - 28, face + 25])}
    elif p['hands'] == 'chest':
        sh = m[2][1]
        y = sh[1] + 120
        targets = {LEFT_ARM: np.array([-22.0, y, sh[2] + 150]), RIGHT_ARM: np.array([22.0, y, sh[2] + 150])}
    elif p['hands'] == 'one':
        targets = {RIGHT_ARM: np.array([60.0, -BENCH_H - 25, face + 45])}
    for arm_recs, target in targets.items():
        arm = cw.Arm(group, arm_recs)
        side = -1 if arm_recs == LEFT_ARM else 1
        pole = chest_m @ np.array([side * 0.7, 0.7, -0.2])
        hand_w = chest_m @ cw.rot_x(-70)
        sh_l, el_l, hand_l, _ = arm.solve(chest_m, chest_t, target, hand_w, pole)
        for rec, mat in zip(arm_recs, (sh_l, el_l, hand_l)):
            q[rot_of(h, rec)] = fit13(cw.game_q(mat))
    return q, root


def bench_tris(face, x=0.0):
    """The bench stand-in: a dark red box (and a lighter cap) as flat triangles."""
    x0, x1, z0, z1 = x - BENCH_W / 2, x + BENCH_W / 2, face, face + BENCH_D
    tris = []

    def box(xa, xb, ya, yb, za, zb, rgb):
        c = [(xa, ya, za), (xb, ya, za), (xb, yb, za), (xa, yb, za), (xa, ya, zb), (xb, ya, zb), (xb, yb, zb), (xa, yb, zb)]
        for a, b, cc, d, shade in ((0, 1, 2, 3, 1.0), (4, 5, 6, 7, 0.6), (0, 3, 7, 4, 0.75), (1, 2, 6, 5, 0.75),
                                   (3, 2, 6, 7, 1.15), (0, 1, 5, 4, 0.5)):
            col = tuple(min(255, int(v * shade)) for v in rgb)
            tris.append(((c[a], c[b], c[cc]), col))
            tris.append(((c[a], c[cc], c[d]), col))
    box(x0 + 20, x1 - 20, -BENCH_H + 40, -60, z0 + 30, z1, (110, 25, 20))
    box(x0, x1, -BENCH_H, -BENCH_H + 40, z0, z1, (150, 30, 25))
    box(x0, x1, -60, 0, z0, z1, (150, 30, 25))
    # Floor patch.
    box(-700, 700, 0, 4, -700, 700, (70, 72, 78))
    return tris


VIEWS = dict(side=-math.pi / 2, over_shoulder=-0.65, behind=0.0)


def blend(group, a, b, u):
    """Per-joint slerp between two (quaternions, root) poses (concept only)."""
    qa, ra = a
    qb, rb = b
    q = {j: fit13([int(round(v)) for v in _slerp(qa[j], qb[j], u)]) for j in qa}
    return q, ra + (rb - ra) * u


def _slerp(a, b, u):
    v = t.slerp(a, b, u)
    n = float(np.linalg.norm(v))
    return [x * 4096.0 / n for x in v] if n > 0 else [0, 0, 0, 4096]


def animation(group, name, out, frames=(10, 10, 24, 10), size=(300, 300), yaw=-0.65):
    """Concept GIF: stand, kneel, hold (a breath), rise. Not the final clip."""
    from PIL import Image
    h = group.hierarchies[t.DUKE_HIERARCHY]
    p = POSES[name]
    stand = (carried(group, IDLE), np.array([0.0, -515.0, 0.0]))
    kneel = build(group, p)
    seq = [stand] * 3
    down, hold, up, rest = frames
    for i in range(1, down + 1):
        u = i / down
        seq.append(blend(group, stand, kneel, u * u * (3 - 2 * u)))
    for i in range(hold):
        q, r = kneel
        breath = math.sin(math.pi * 2 * i / hold) * 6.0
        seq.append((q, r + np.array([0.0, breath, 0.0])))
    for i in range(1, up + 1):
        u = i / up
        seq.append(blend(group, kneel, stand, u * u * (3 - 2 * u)))
    seq += [stand] * rest
    ims = []
    tmp = out / f'_{name}.png'
    for q, r in seq:
        t.render(group, h, t.pose(h, q, root_position=r), tmp, size=size, yaw=yaw, pitch=0.2, distance=1700.0,
                 center=np.array([0.0, -330.0, 40.0]), extra=bench_tris(p['face']))
        ims.append(Image.open(tmp).convert('P', palette=Image.ADAPTIVE))
    tmp.unlink()
    gif = out / f'{name}-concept.gif'
    ims[0].save(gif, save_all=True, append_images=ims[1:], duration=66, loop=0)
    return gif


def render_pose(group, name, out, size=(420, 360)):
    h = group.hierarchies[t.DUKE_HIERARCHY]
    p = POSES[name]
    q, root = build(group, p)
    mats = world(h, q, root)
    paths = []
    for view, yaw in VIEWS.items():
        path = out / f'{name}-{view}.png'
        t.render(group, h, mats, path, size=size, yaw=yaw, pitch=0.18, distance=1500.0,
                 center=np.array([0.0, -300.0, 40.0]), extra=bench_tris(p['face']))
        paths.append(path)
    return paths


# ------------------------------------------------------------ staged kneel
# The user's direction (2026-12-18): onto one knee first, then onto both.
# Keyed states solved with IK on every frame: a planted foot never moves; a
# moving foot lifts and steps. Distances relative to where Duke stands.
STAGED_FACE = 150.0            # bench near face, ahead of the standing pelvis
KNEE_Z = -60.0                 # both knees end here (under the hips)
TOE_BACK = np.array([0.0, 0.25, -1.0])


def _qm(m):
    return cw.quat_of(m)       # (w, x, y, z)


def slerp_m(a, b, u):
    qa, qb = _qm(a), _qm(b)
    if qa @ qb < 0:
        qb = -qb
    d = float(np.clip(qa @ qb, -1.0, 1.0))
    if d > 0.9995:
        q = qa + (qb - qa) * u
    else:
        th = math.acos(d)
        q = (math.sin((1 - u) * th) * qa + math.sin(u * th) * qb) / math.sin(th)
    return cw.textbook(q / np.linalg.norm(q))


def _standing(group):
    h = group.hierarchies[t.DUKE_HIERARCHY]
    idle = carried(group, IDLE)
    m = world(h, idle, np.array([0.0, -515.0, 0.0]))
    return idle, {LEFT_LEG: (m[12][1], m[12][0]), RIGHT_LEG: (m[16][1], m[16][0])}


def kneel_leg(group, leg_recs, side):
    """Ankle (position, world rotation) for a knee on the floor at KNEE_Z."""
    leg = cw.Leg(group, leg_recs)
    knee = np.array([side * 50.0, -45.0, KNEE_Z])
    return knee + np.array([side * 6, 8.0, -250.0]), cw.align(leg.toe, TOE_BACK)


# The genuflect at the in-game prie-dieu (box 0: 406 x 470 x 210; the step at
# its front, the upright with the cap at its back): Duke's standing pelvis is
# GEN_FACE before the box's front face (prayer_face_distance in
# prayer_kneel.inc), the cap's middle CAP_Z behind that face.
GEN_FACE = 85.0
CAP_Z = 170.0


def prie_dieu_tris(face, x=0.0, width=220.0):
    """The in-game bench, roughly: the step in front, the upright and its cap behind."""
    x0, x1, z0, z1 = x - width / 2, x + width / 2, face, face + BENCH_D
    tris = []

    def box(xa, xb, ya, yb, za, zb, rgb):
        c = [(xa, ya, za), (xb, ya, za), (xb, yb, za), (xa, yb, za), (xa, ya, zb), (xb, ya, zb), (xb, yb, zb), (xa, yb, zb)]
        for a, b, cc, d, shade in ((0, 1, 2, 3, 1.0), (4, 5, 6, 7, 0.6), (0, 3, 7, 4, 0.75), (1, 2, 6, 5, 0.75),
                                   (3, 2, 6, 7, 1.15), (0, 1, 5, 4, 0.5)):
            col = tuple(min(255, int(v * shade)) for v in rgb)
            tris.append(((c[a], c[b], c[cc]), col))
            tris.append(((c[a], c[cc], c[d]), col))
    box(x0, x1, -70, 0, z0, z0 + 90, (150, 30, 25))                      # the step
    box(x0 + 10, x1 - 10, -BENCH_H + 30, 0, z1 - 60, z1, (110, 25, 20))  # the upright
    box(x0 - 10, x1 + 10, -BENCH_H, -BENCH_H + 30, z0 + CAP_Z - 45, z1, (160, 32, 26))   # the cap
    box(-700, 700, 0, 4, -700, 700, (70, 72, 78))
    return tris


def states(group):
    """STAND, ONE (left knee down, right foot planted), TWO (both knees)."""
    idle, feet = _standing(group)
    two = {LEFT_LEG: kneel_leg(group, LEFT_LEG, -1), RIGHT_LEG: kneel_leg(group, RIGHT_LEG, 1)}
    return dict(
        stand=dict(pelvis=np.array([0.0, -515.0, 0.0]), lean=0, chest=0, head=0, legs=feet, hands=None, hand_w=0.0),
        one=dict(pelvis=np.array([12.0, -322.0, KNEE_Z + 8]), lean=6, chest=4, head=14,
                 legs={LEFT_LEG: two[LEFT_LEG], RIGHT_LEG: feet[RIGHT_LEG]}, hands='knee', hand_w=1.0),
        two=dict(pelvis=np.array([0.0, -322.0, KNEE_Z + 20]), lean=16, chest=8, head=20, legs=two, hands='cap',
                 hand_w=1.0),
        # Chosen (option C): the genuflect. Left knee down, right foot planted,
        # right hand on the bench's cap, left hand on the raised right knee,
        # chest over the knee, head bowed.
        gen=dict(pelvis=np.array([12.0, -322.0, KNEE_Z + 8]), lean=10, chest=10, head=30,
                 legs={LEFT_LEG: two[LEFT_LEG], RIGHT_LEG: feet[RIGHT_LEG]}, hands='genuflect', hand_w=1.0))


def solve_state(group, st, hand_mix=None):
    """Quaternions and root for a (possibly blended) state."""
    h = group.hierarchies[t.DUKE_HIERARCHY]
    idle = carried(group, IDLE)
    q = dict(idle)
    loc = lambda r: t.quat_matrix(idle[r])
    q[0] = fit13(cw.game_q(cw.rot_x(st['lean']) @ loc(0)))
    q[rot_of(h, 1)] = fit13(cw.game_q(loc(rot_of(h, 1)) @ cw.rot_x(st['chest'])))
    q[rot_of(h, 9)] = fit13(cw.game_q(loc(rot_of(h, 9)) @ cw.rot_x(st['head'])))
    root = st['pelvis']
    m = world(h, q, root)
    pel_m, pel_t = m[0]
    fwd = pel_m @ np.array([0.0, 0.0, 1.0])
    for leg_recs in (LEFT_LEG, RIGHT_LEG):
        ankle, ankle_w = st['legs'][leg_recs]
        leg = cw.Leg(group, leg_recs)
        hip_l, knee_l, ankle_l, _ = leg.solve(pel_m, pel_t, np.asarray(ankle, float), ankle_w, fwd)
        for rec, mat in zip(leg_recs[:3], (hip_l, knee_l, ankle_l)):
            q[rot_of(h, rec)] = fit13(cw.game_q(mat))
    m = world(h, q, root)
    chest_m, chest_t = m[1]
    # Hands: per arm (target, weight); the arm's idle pose slerped to the IK.
    for arm_recs, (target, w) in (hand_mix or {}).items():
        if target is None or w <= 0:
            continue
        arm = cw.Arm(group, arm_recs)
        side = -1 if arm_recs == LEFT_ARM else 1
        pole = chest_m @ np.array([side * 0.7, 0.7, -0.2])
        hand_w = chest_m @ cw.rot_x(-70)
        sol = arm.solve(chest_m, chest_t, target, hand_w, pole)
        for rec, mat in zip(arm_recs, sol[:3]):
            r = rot_of(h, rec)
            q[r] = fit13(cw.game_q(slerp_m(loc(r), mat, w)))
    return q, root, m


def hand_targets(m, kind):
    if kind == 'cap':
        return {LEFT_ARM: np.array([-26.0, -BENCH_H - 28, STAGED_FACE + 25]),
                RIGHT_ARM: np.array([26.0, -BENCH_H - 28, STAGED_FACE + 25])}
    if kind == 'genuflect':
        knee = m[15][1]
        return {RIGHT_ARM: np.array([40.0, -BENCH_H - 22, GEN_FACE + CAP_Z]),
                LEFT_ARM: knee + np.array([-30.0, -40.0, 10.0])}
    if kind == 'knee':
        knee = m[15][1]
        return {RIGHT_ARM: knee + np.array([-10.0, -45.0, 20.0]), LEFT_ARM: None}
    return {LEFT_ARM: None, RIGHT_ARM: None}


def ease(u):
    return u * u * (3 - 2 * u)


def blend_state(group, a, b, u, lift_leg=None, lift=60.0):
    """State between a and b; the moving foot lifts on an arc; hands carried."""
    e = ease(u)
    st = dict(pelvis=a['pelvis'] + (b['pelvis'] - a['pelvis']) * e,
              lean=a['lean'] + (b['lean'] - a['lean']) * e, chest=a['chest'] + (b['chest'] - a['chest']) * e,
              head=a['head'] + (b['head'] - a['head']) * e, legs={})
    for leg in (LEFT_LEG, RIGHT_LEG):
        (pa, ma), (pb, mb) = a['legs'][leg], b['legs'][leg]
        pos = np.asarray(pa, float) + (np.asarray(pb, float) - np.asarray(pa, float)) * e
        if leg == lift_leg:
            pos = pos + np.array([0.0, -lift * math.sin(math.pi * u), 0.0])
        st['legs'][leg] = (pos, slerp_m(ma, mb, e))
    # Hands: solve each end's targets on the blended body, then weight.
    _, _, m = solve_state(group, st)
    ta, tb = hand_targets(m, a['hands']), hand_targets(m, b['hands'])
    mix = {}
    for arm in (LEFT_ARM, RIGHT_ARM):
        xa, xb = ta[arm], tb[arm]
        wa, wb = (a['hand_w'] if xa is not None else 0.0), (b['hand_w'] if xb is not None else 0.0)
        if xa is not None and xb is not None:
            mix[arm] = (xa + (xb - xa) * e, 1.0)
        elif xb is not None:
            mix[arm] = (xb, wb * e)
        elif xa is not None:
            mix[arm] = (xa, wa * (1 - e))
    return st, mix


def staged_sequence(group, frames=dict(down=11, pause=3, second=10, hold=24, rise2=9, rise1=10, rest=5)):
    s = states(group)
    seq = []
    still = lambda name: blend_state(group, s[name], s[name], 1.0)
    seq += [still('stand')] * 3
    seq += [blend_state(group, s['stand'], s['one'], i / frames['down'], lift_leg=LEFT_LEG)
            for i in range(1, frames['down'] + 1)]
    seq += [still('one')] * frames['pause']
    seq += [blend_state(group, s['one'], s['two'], i / frames['second'], lift_leg=RIGHT_LEG, lift=90.0)
            for i in range(1, frames['second'] + 1)]
    for i in range(frames['hold']):
        st, mix = still('two')
        st = dict(st, pelvis=st['pelvis'] + np.array([0.0, 5.0 * math.sin(2 * math.pi * i / frames['hold']), 0.0]))
        seq.append((st, mix))
    seq += [blend_state(group, s['two'], s['one'], i / frames['rise2'], lift_leg=RIGHT_LEG, lift=90.0)
            for i in range(1, frames['rise2'] + 1)]
    seq += [blend_state(group, s['one'], s['stand'], i / frames['rise1'], lift_leg=LEFT_LEG)
            for i in range(1, frames['rise1'] + 1)]
    seq += [still('stand')] * frames['rest']
    return seq


def render_staged(group, out, size=(300, 300)):
    from PIL import Image
    h = group.hierarchies[t.DUKE_HIERARCHY]
    out.mkdir(parents=True, exist_ok=True)
    seq = staged_sequence(group)
    views = dict(over_shoulder=-0.65, side=-math.pi / 2)
    gifs = []
    tmp = out / '_staged.png'
    for view, yaw in views.items():
        ims = []
        for st, mix in seq:
            q, root, _ = solve_state(group, st, mix)
            t.render(group, h, t.pose(h, q, root_position=root), tmp, size=size, yaw=yaw, pitch=0.2,
                     distance=1700.0, center=np.array([0.0, -330.0, 0.0]), extra=bench_tris(STAGED_FACE))
            ims.append(Image.open(tmp).convert('RGB'))
        pal = [im.convert('P', palette=Image.ADAPTIVE) for im in ims]
        gif = out / f'staged-{view}.gif'
        pal[0].save(gif, save_all=True, append_images=pal[1:], duration=66, loop=0)
        gifs.append(gif)
        # Key stills: standing, one knee, both knees.
        s = states(group)
        for name in ('one', 'two'):
            st, mix = blend_state(group, s[name], s[name], 1.0)
            q, root, _ = solve_state(group, st, mix)
            t.render(group, h, t.pose(h, q, root_position=root), out / f'staged-{name}-{view}.png', size=(420, 360),
                     yaw=yaw, pitch=0.18, distance=1500.0, center=np.array([0.0, -300.0, 0.0]),
                     extra=bench_tris(STAGED_FACE))
    tmp.unlink()
    return gifs


# ------------------------------------------------------- in-game genuflect
# The user's choice (2026-12-18): option C, the genuflect, entered and left in
# stages. A fixed-length prayer (no hold on E). Host clip GENUFLECT_CLIP,
# written onto every joint by prayer_kneel.inc; keys every KEY_STEP_MS, root
# command = (pelvis right, pelvis height above the floor, pelvis forward) in
# Duke's frame: the host moves Duke by the x/z offset and sets the height.
GENUFLECT_CLIP = 81           # host extra clip id (group 0xffff); prayer_clip in prayer_kneel.inc
KEY_STEP_MS = 50
DOWN_MS, PRAY_MS, RISE_MS = 750, 1600, 900   # prayer_down_ms, prayer_pray_ms, prayer_rise_ms
GEN_JOINTS = tuple(range(17))


def genuflect_states(group):
    """(state, hand mix) at host time ms, 0..DOWN+PRAY+RISE."""
    s = states(group)

    def at(ms):
        if ms <= DOWN_MS:
            return blend_state(group, s['stand'], s['gen'], ms / DOWN_MS, lift_leg=LEFT_LEG)
        if ms <= DOWN_MS + PRAY_MS:
            u = (ms - DOWN_MS) / PRAY_MS
            st, mix = blend_state(group, s['gen'], s['gen'], 1.0)
            breath = math.sin(math.pi * u)        # one slow breath, in and out
            st = dict(st, pelvis=st['pelvis'] + np.array([0.0, 4.0 * breath, 0.0]),
                      head=st['head'] + 8.0 * breath, chest=st['chest'] + 3.0 * breath)
            return st, mix
        u = min(1.0, (ms - DOWN_MS - PRAY_MS) / RISE_MS)
        return blend_state(group, s['gen'], s['stand'], u, lift_leg=LEFT_LEG)
    return at


def genuflect_keys(group):
    at = genuflect_states(group)
    total = DOWN_MS + PRAY_MS + RISE_MS
    out = []
    for ms in range(0, total + 1, KEY_STEP_MS):
        st, mix = at(ms)
        q, root, _ = solve_state(group, st, mix)
        out.append((q, root))
    return out


def genuflect_frames(group):
    fr = []
    for q, root in genuflect_keys(group):
        cmds = [dict(joint=0, root=[int(round(root[0])), int(round(-root[1])), int(round(root[2]))], flags=2)]
        cmds += [dict(joint=j, q=list(fit13(q[j])), flags=0) for j in GEN_JOINTS]
        fr.append(dict(events=0, ticks=cw.HOST_TICKS, commands=cmds))
    return cw.host_frames(fr, keep_root=True)


def pack_entries(group):
    return [dict(group=0xffff, clip=GENUFLECT_CLIP, source_sha256='00' * 32, frames=genuflect_frames(group))]


def render_genuflect(group, out, size=(320, 300)):
    from PIL import Image
    h = group.hierarchies[t.DUKE_HIERARCHY]
    out.mkdir(parents=True, exist_ok=True)
    keys = genuflect_keys(group)
    tmp = out / '_g.png'
    gifs = []
    for view, yaw in (('over_shoulder', -0.65), ('side', -math.pi / 2)):
        ims = []
        for q, root in [keys[0]] * 6 + keys + [keys[-1]] * 8:
            t.render(group, h, t.pose(h, q, root_position=root), tmp, size=size, yaw=yaw, pitch=0.2,
                     distance=1700.0, center=np.array([0.0, -330.0, 0.0]), extra=prie_dieu_tris(GEN_FACE))
            ims.append(Image.open(tmp).convert('RGB').convert('P', palette=Image.ADAPTIVE))
        gif = out / f'genuflect-{view}.gif'
        ims[0].save(gif, save_all=True, append_images=ims[1:], duration=KEY_STEP_MS, loop=0)
        gifs.append(gif)
    tmp.unlink()
    return gifs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--render', type=Path, required=True)
    ap.add_argument('--pose', default='ABC')
    ap.add_argument('--gif', action='store_true')
    ap.add_argument('--staged', action='store_true', help='the one-knee-then-both kneel (D22H10 direction)')
    ap.add_argument('--genuflect', action='store_true', help='the chosen in-game genuflect clip (host clip 81)')
    a = ap.parse_args()
    a.render.mkdir(parents=True, exist_ok=True)
    group = t.Group(0)
    if a.genuflect:
        for gif in render_genuflect(group, a.render):
            print(gif)
        return
    if a.staged:
        for gif in render_staged(group, a.render):
            print(gif)
        return
    for name in a.pose:
        for path in render_pose(group, name, a.render):
            print(path)
        if a.gif:
            print(animation(group, name, a.render))


if __name__ == '__main__':
    main()
