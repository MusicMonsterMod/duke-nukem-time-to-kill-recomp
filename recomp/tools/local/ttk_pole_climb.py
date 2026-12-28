#!/usr/bin/env python3
"""D35I4: Duke's pole and chain climb at ladder pace (candidates for the user).

The original hang-climb 194/195 rises about 640 units a second; the ladder
(188/189) about 740. Playing 194/195 faster is ruled out (no sped-up clips), so
the pole climb is authored the way D35I2 authored the wall climb (note 232):
the ladder's two strokes give the rhythm, body and reach, and the hands and
feet are posed onto the pole by inverse kinematics. The cycle is sampled by
distance climbed (KEYS keys over the cycle's rise), so the host can drive it
by the distance Duke actually climbs and the holding hand never slips.

The original places Duke POLE_Z from the pole's axis along his heading, both
feet together near his center and the hands one above the other (194/195,
measured with t.pose). Styles (the user picks one):

- A grip (chosen, STYLE): hand over hand on the pole, the feet pinching it in front, knees a
  little out; the closest to the original pole look.
- B frog: knees wide, the soles pressing the pole's sides, the body pulled in.
- C rope: one leg hooked round the pole, the other foot on it; the feet clamp
  while the legs straighten and the hands climb, then both draw up together
  while the hands hold.

Duke-local frame: x right, y down, z ahead (toward the pole).

  python3 recomp/tools/local/ttk_pole_climb.py --render OUT_DIR [--styles A,B,C] [--today]
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from np_lite import np  # numpy, or a small stand-in without it
import ttk_anim as t
import ttk_crouch_walk as cw
import ttk_wall_climb as wc

KEYS = wc.KEYS
POLE_CLIP = 73                # host extra clip id (group 0xffff); pole_climb_clip in pole_climb_pose.inc
STYLE = 'A'                   # chosen by the user (2026-12-06): grip
POLE_Z = 225.0                # the original places Duke this far from the axis (pole_climb.inc)
POLE_R = 34.0                 # drawn radius (a street pole)
TODAY = (194, 195)            # the original hang-climb strokes

STYLES = {
    'A': dict(name='grip', hand_x=34.0, hand_z=POLE_Z - 30, hand_up=20.0, elbow_down=0.55,
              foot_x=26.0, foot_z=POLE_Z - 95, knee_out=0.55, feet='ladder'),
    'B': dict(name='frog', hand_x=40.0, hand_z=POLE_Z - 20, hand_up=-10.0, elbow_down=0.15,
              foot_x=64.0, foot_z=POLE_Z - 40, knee_out=1.0, feet='ladder', foot_lift=-110.0),
    'C': dict(name='rope', hand_x=30.0, hand_z=POLE_Z - 28, hand_up=10.0, elbow_down=0.6,
              foot_x=0.0, foot_z=POLE_Z - 95, knee_out=0.35, feet='rope',
              hook=dict(x=44.0, z=POLE_Z - 10), high=215.0, hold=0.62),
}


def _smooth(u):
    u = min(max(u, 0.0), 1.0)
    return u * u * (3 - 2 * u)


class PoleClimb(wc.Climb):
    def __init__(self, group, style='A'):
        super().__init__(group)
        self.st = STYLES[style]

    def _rope_foot(self, d, stroke, start):
        """Relative foot depth below the pelvis for the rope style: clamped (fixed
        in the world) for the first `hold` of a stroke while the legs straighten,
        then drawn up together back to `high` below the pelvis."""
        st = self.st
        r = self.rise[stroke]
        u = (d % self.cycle - start) / r
        if u <= st['hold']:
            return st['high'] + u * r
        v = _smooth((u - st['hold']) / (1 - st['hold']))
        return st['high'] + st['hold'] * r * (1 - v)

    def pose(self, d, params=None):
        st = {**self.st, **(params or {})}
        q, y = self.raw(d)
        m = self.mats(q, y)
        out = dict(q)
        pm, pt = m[0]
        stroke, start = self.stroke_at(d)
        for recs, rots, sx in wc.LEGS:
            leg = cw.Leg(self.g, recs)
            ankle = m[recs[2]][1]
            if st['feet'] == 'rope':
                depth = self._rope_foot(d, stroke, start)
                ay = pt[1] + depth
                if sx < 0:   # the left leg hooks round behind the pole, the right foot stands on it
                    target = np.array([st['hook']['x'], ay - 30.0, st['hook']['z']])
                else:
                    target = np.array([sx * 18.0, ay, st['foot_z']])
            else:
                target = np.array([sx * st['foot_x'], ankle[1] + st.get('foot_lift', 0.0), st['foot_z']])
            fwd = np.array([sx * st['knee_out'], 0.0, 1 - st['knee_out'] * 0.5])
            hip, knee, ank, _ = leg.solve(pm, pt, target, m[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(hip), cw.game_q(knee), cw.game_q(ank)
        m2 = self.mats(out, y)
        cm, ct = m2[1]
        grip_side = wc.GRIP[stroke]
        for recs, rots, sx in wc.ARMS:
            arm = cw.Arm(self.g, recs)
            hy = m[recs[2]][1][1]
            if sx == grip_side:
                hy = self.hand_y(recs, start)
            else:
                prev = (stroke - 1) % len(self.rise)
                held = self.hand_y(recs, self.stroke_start(prev)) + (self.cycle if prev > stroke else 0.0)
                u = min(max((d % self.cycle - start) / (wc.RELEASE * self.rise[stroke]), 0.0), 1.0)
                hy = held + (hy - held) * (u * u * (3 - 2 * u))
            target = np.array([sx * st['hand_x'], hy - st['hand_up'], st['hand_z']])
            fwd = np.array([sx * 0.8, st['elbow_down'], -0.3])
            sh, fo, ha, _ = arm.solve(cm, ct, target, m[recs[2]][0], fwd / np.linalg.norm(fwd))
            out[rots[0]], out[rots[1]], out[rots[2]] = cw.game_q(sh), cw.game_q(fo), cw.game_q(ha)
        return {j: wc.fit13(out[j]) for j in wc.WRITE_JOINTS if j in out}


class Today(wc.Climb):
    """The original 194/195, sampled by distance like the candidates."""

    def __init__(self, group):
        self.g = group if isinstance(group, t.Group) else t.Group(group)
        self.h = self.g.hierarchies[t.DUKE_HIERARCHY]
        self.strokes = [self._keys(a) for a in TODAY]
        self.rise = [-s[-1][2] for s in self.strokes]
        self.cycle = sum(self.rise)

    def pose(self, d, params=None):
        return self.raw(d)[0]


def frames(group, style=None, params=None):
    c = PoleClimb(group, style or STYLE)
    fr = []
    for k in range(KEYS):
        q = c.pose(k * c.cycle / KEYS, params)
        fr.append(dict(events=0, ticks=cw.HOST_TICKS, commands=[dict(joint=j, q=q[j], flags=0) for j in sorted(q)]))
    return cw.host_frames(fr)


def pack_entries(group):
    return [dict(group=0xffff, clip=POLE_CLIP, source_sha256='00' * 32, frames=frames(group))]


def pole_tris(y_top, y_bottom, sides=10):
    out = []
    for k in range(sides):
        a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        p = [(POLE_R * math.sin(a), POLE_R * math.cos(a) + POLE_Z) for a in (a0, a1)]
        shade = int(95 + 70 * (0.5 + 0.5 * math.cos((a0 + a1) / 2 + 2.3)))
        rgb = (shade, int(shade * 0.92), int(shade * 0.8))
        v = [(p[0][0], y_top, p[0][1]), (p[1][0], y_top, p[1][1]), (p[0][0], y_bottom, p[0][1]), (p[1][0], y_bottom, p[1][1])]
        out += [((v[0], v[1], v[2]), rgb), ((v[1], v[3], v[2]), rgb)]
    return out


VIEWS = (('behind', -0.6), ('side', math.pi / 2), ('front', 2.45))


def render(climb, out, label, pace, fps=24, cycles=2, size=(400, 340)):
    """GIFs of `cycles` cycles at `pace` units a second, the pole drawn."""
    from PIL import Image, ImageDraw
    out.mkdir(parents=True, exist_ok=True)
    n = int(round(cycles * climb.cycle / pace * fps))
    paths = []
    for name, yaw in VIEWS:
        ims = []
        for i in range(n):
            d = i * pace / fps
            q = climb.pose(d)
            m = climb.mats(q, -d)
            p = out / '_frame.png'
            t.render(climb.g, climb.h, m, p, size=size, yaw=yaw, pitch=0.1, distance=2150,
                     center=(0, -d - 80, 110), extra=pole_tris(-d - 1600, -d + 900))
            im = Image.open(p).convert('RGB')
            ImageDraw.Draw(im).text((6, 6), f'{label}   {pace:.0f} units/s   {name}', fill=(255, 230, 120))
            ims.append(im)
        path = out / f'pole-{label.split()[0].lower()}-{name}.gif'
        ims[0].save(path, save_all=True, append_images=ims[1:], duration=int(1000 / fps), loop=0)
        (out / '_frame.png').unlink()
        paths.append(path)
    return paths


def reach_error(climb, n=128):
    """Largest slip of a holding hand along the pole between samples (units)."""
    worst = 0.0
    for i in range(n):
        d0, d1 = i * climb.cycle / n, (i + 0.5) * climb.cycle / n
        if climb.stroke_at(d0)[0] != climb.stroke_at(d1)[0]:
            continue
        side = wc.GRIP[climb.stroke_at(d0)[0]]
        rec = 4 if side < 0 else 7
        a = climb.mats(climb.pose(d0), -d0)[rec][1]
        b = climb.mats(climb.pose(d1), -d1)[rec][1]
        worst = max(worst, float(np.linalg.norm(a - b)))
    return worst


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--group', type=int, default=0)
    ap.add_argument('--render', type=Path)
    ap.add_argument('--styles', default='A,B,C')
    ap.add_argument('--today', action='store_true')
    a = ap.parse_args()
    g = t.Group(a.group)
    ladder = 740.0
    for s in a.styles.split(','):
        c = PoleClimb(g, s)
        print(f'{s} ({STYLES[s]["name"]}): cycle {c.cycle:.0f}, holding-hand slip {reach_error(c):.1f} units')
        if a.render:
            print(render(c, a.render, f'{s} {STYLES[s]["name"]}', ladder))
    if a.today:
        c = Today(g)
        print(f'today: cycle {c.cycle:.0f}')
        if a.render:
            print(render(c, a.render, 'Today (194/195)', 640.0))


if __name__ == '__main__':
    main()
