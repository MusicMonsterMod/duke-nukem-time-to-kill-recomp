"""Blender side of render_automap_duke.py (D70B; run by it:
blender -b DUKE.blend --python this -- OUTDIR).

Duke's own model (ttk_anim.py blender-export with animations 10, 72 and 74),
posed on his walk and seen from above as a 90s pre-rendered sprite:
- the walk is two half-cycle clips laid end to end: 72 (left leg leads) then
  74 (right leg leads), 150 ticks each; chest and head follow them;
- the right arm holds animation 10's aim; the left arm rests forward;
- a small original low-poly pistol is held in the right hand (joint id 15);
- smooth shading, linear texels, the Standard view transform, a key light
  from the picture's upper left and a rim light, Cycles at 512 px;
- a perspective camera (70 mm, 1600 units) tilted 15 degrees behind
  vertical, so head and shoulders lead and the torso hides the leading leg;
- the legs at 70 percent of the walk's stride about its middle (each frame
  blended toward the mean of itself and the same step on the other leg), so
  each boot in turn peeks out behind the body, as on EDuke32's tile;
- each hip turned 7 degrees outward about his forward axis, a touch wider
  stance, so the trailing boot shows on its own side.
  TTK_DUKE_STRIDE, TTK_DUKE_SPREAD, TTK_DUKE_TILT and TTK_DUKE_PHASES override them for
  studies (TTK_DUKE_VIEW=side and TTK_DUKE_FEET=1 show the pose and print
  where the feet land).
Writes top_0..3.png in walk order, a quarter cycle apart, frame 0 (standing)
the most compact.
"""
import math
import os
import sys

import bpy

TILT_DEFAULT, STRIDE_DEFAULT = 15, 0.7   # D70B: 70% of the walk's stride about its middle
# Walk ticks of the four frames, a quarter cycle apart; frame 0 (standing)
# is the most compact (74 at tick 0), then each leg trails once.
PHASES_DEFAULT = '151,226,0,75'
SPREAD_DEFAULT = 7.0   # degrees each hip turns outward (a touch wider stance)
from mathutils import Matrix, Vector

out = sys.argv[sys.argv.index('--') + 1]
os.makedirs(out, exist_ok=True)
sc = bpy.context.scene
arm = bpy.data.objects['TTK_Duke']
mesh = bpy.data.objects['TTK_Duke_mesh']



def bone(rot):
    """A pose bone by its animation joint id: the costumes order their joints
    differently, but the ids mean the same body part in all of them."""
    return next(pb for pb in arm.pose.bones if pb.bone.get('ttk_rot_id') == rot)


R_CHEST, R_HEAD, R_RIGHT_HAND = 9, 16, 15
R_LEFT_HIP, R_LEFT_FOOT, R_RIGHT_HIP, R_RIGHT_FOOT = 1, 4, 5, 8
ad = arm.animation_data
ad.action = None
for t in list(ad.nla_tracks):
    ad.nla_tracks.remove(t)


def strip(prefix, start):
    a = next(x for x in bpy.data.actions if x.name.startswith(prefix))
    tr = ad.nla_tracks.new()
    tr.name = f'{prefix}{start}'
    st = tr.strips.new(tr.name, int(start), a)
    st.extrapolation = 'NOTHING'
    return st


WALK2 = 151   # 74 starts after 72's 150 ticks
for part in ('legs', 'chest_head'):
    strip(f'a072_{part}', 0)
    strip(f'a074_{part}', WALK2)
strip('a010_right_arm', 0).extrapolation = 'HOLD'


def box(name, size, loc, mat):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.object
    o.name = name
    o.scale = size
    bpy.ops.object.transform_apply(scale=True)
    o.data.materials.append(mat)
    return o


metal = bpy.data.materials.new('gunmetal')
metal.use_nodes = True
b = metal.node_tree.nodes['Principled BSDF']
b.inputs['Base Color'].default_value = (0.09, 0.09, 0.1, 1)
b.inputs['Metallic'].default_value = 0.85
b.inputs['Roughness'].default_value = 0.3
sc.frame_set(0)
hand = bone(R_RIGHT_HAND)
hp = (arm.matrix_world @ hand.matrix).translation
parts = [box('slide', (18, 120, 22), hp + Vector((0, 60, 20)), metal),
         box('grip', (16, 28, 46), hp + Vector((0, 8, -4)), metal)]
bpy.ops.object.select_all(action='DESELECT')
for p in parts:
    p.select_set(True)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
gun = bpy.context.object
gun.parent = arm
gun.parent_type = 'BONE'
gun.parent_bone = hand.name
gun.matrix_parent_inverse = (arm.matrix_world @ hand.matrix @ Matrix.Translation(hand.bone.tail - hand.bone.head)).inverted()

for p in mesh.data.polygons:
    p.use_smooth = True
for m in mesh.data.materials:
    for n in m.node_tree.nodes:
        if n.type == 'TEX_IMAGE':
            n.interpolation = 'Linear'
        if n.type == 'BSDF_PRINCIPLED':
            n.inputs['Roughness'].default_value = 0.4
            n.inputs['Specular IOR Level'].default_value = 0.6

sc.render.engine = 'CYCLES'
sc.cycles.samples = 96
sc.cycles.use_denoising = False
sc.cycles.seed = 0
sc.view_settings.view_transform = 'Standard'
sc.view_settings.look = 'None'
sc.render.film_transparent = True
sc.render.resolution_x = sc.render.resolution_y = 512
w = bpy.data.worlds.new('w')
sc.world = w
w.use_nodes = True
w.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.7


def light(name, energy, rot):
    d = bpy.data.lights.new(name, 'SUN')
    d.energy = energy
    d.angle = math.radians(8)
    o = bpy.data.objects.new(name, d)
    sc.collection.objects.link(o)
    o.rotation_euler = rot


light('key', 6.0, (math.radians(30), math.radians(-30), 0))
light('rim', 2.0, (math.radians(-60), math.radians(40), 0))
cam_d = bpy.data.cameras.new('cam')
cam_d.clip_end = 10000
cam_d.lens = 70
cam = bpy.data.objects.new('cam', cam_d)
sc.collection.objects.link(cam)
sc.camera = cam
TILT, DIST = math.radians(float(os.environ.get('TTK_DUKE_TILT', TILT_DEFAULT))), 1600
STRIDE = float(os.environ.get('TTK_DUKE_STRIDE', STRIDE_DEFAULT))
SPREAD = float(os.environ.get('TTK_DUKE_SPREAD', SPREAD_DEFAULT))
# The legs: the stride shrunk about its middle. Each frame's leg pose is
# blended toward the mean of itself and the pose half a cycle later (the same
# step on the other leg), by STRIDE, so both legs keep taking turns behind him
# but stay inside the body's outline as on EDuke32's tile. Leg bones are
# rotation ids 1-8 (both legs) and the root (0, which also carries the hips).
legs = [pb for pb in arm.pose.bones if pb.bone.get('ttk_rot_id') in range(0, 9)]
leg_tracks = [t for t in ad.nla_tracks if '_legs' in t.name]


def leg_pose(f):
    for t in leg_tracks:
        t.mute = False
    sc.frame_set(f)
    return {pb.name: (pb.rotation_quaternion.copy(), pb.location.copy()) for pb in legs}


def aligned(q, ref):
    return -q if q.dot(ref) < 0 else q


# A quarter of the cycle apart: each leg trails once, with a passing frame
# between (72 and 74 are the two halves, WALK2 ticks apart).
PHASES = [int(x) for x in os.environ.get('TTK_DUKE_PHASES', PHASES_DEFAULT).split(',')]
for k, f in enumerate(PHASES):
    half = f + WALK2 if f < WALK2 else f - WALK2
    walk, other = leg_pose(f), leg_pose(half)
    for t in leg_tracks:
        t.mute = True
    for pb in legs:
        q1, l1 = walk[pb.name]
        q2, l2 = other[pb.name]
        mid = q1.slerp(aligned(q2, q1), 0.5)
        pb.rotation_quaternion = mid.slerp(aligned(q1, mid), STRIDE)
        pb.location = ((l1 + l2) / 2).lerp(l1, STRIDE)
    sc.frame_set(f)   # the other channels (chest, aim) at this frame; muted legs keep ours
    bpy.context.view_layer.update()
    # A wider stance: each hip turned outward by SPREAD degrees about Duke's
    # forward axis (armature +Z), mirrored, through the hip's own joint.
    for rot, side in ((R_LEFT_HIP, 1), (R_RIGHT_HIP, -1)):
        pb = bone(rot)
        head = pb.matrix.translation.copy()
        turn = Matrix.Rotation(math.radians(SPREAD) * side, 4, 'Z')
        pb.matrix = Matrix.Translation(head) @ turn @ Matrix.Translation(-head) @ pb.matrix
        bpy.context.view_layer.update()
    root = arm.matrix_world @ bone(R_CHEST).head
    if os.environ.get('TTK_DUKE_VIEW') == 'side':   # study: the pose from his right
        cam.location = (root.x + 3000, root.y, root.z); cam.rotation_euler = (math.radians(90), 0, math.radians(90))
    else:
        cam.location = (root.x, root.y + 110 - DIST * math.sin(TILT), root.z + DIST * math.cos(TILT))
        cam.rotation_euler = (TILT, 0, 0)
    if os.environ.get('TTK_DUKE_FEET'):   # study: where each foot lands in the picture
        from bpy_extras.object_utils import world_to_camera_view
        bpy.context.view_layer.update()
        for name, rot in (('left_foot', R_LEFT_FOOT), ('right_foot', R_RIGHT_FOOT), ('head', R_HEAD), ('chest', R_CHEST)):
            p = world_to_camera_view(sc, cam, arm.matrix_world @ bone(rot).head)
            print('FOOT', k, name, round(p.x * 64, 1), round((1 - p.y) * 64, 1))
        continue
    sc.render.filepath = os.path.join(out, f'top_{k}.png')
    bpy.ops.render.render(write_still=True)
print('TTK_AUTOMAP_DUKE_OK')
