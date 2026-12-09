"""Blender 4.5.14: the night city's raccoon (docs/regions/CITY.md "Hazards and creatures": pursuit and contact damage,
slightly stronger than the rats, they climb bins and walls).

blender --background --python Tools/build_city_raccoon.py [-- --review out.png]
  -> SourceAssets/Enemies/Raccoon/SK_Raccoon.fbx (skinned, no clips: the runtime poses it, ACityRaccoon)

A common raccoon on all fours at real size: about 52 cm nose to rump plus a 30 cm bushy tail, 27 cm at the shoulder,
its back hunched so the rump stands higher than the shoulders. Against 65 cm Chuck it is nearly his size. Grizzled grey
fur, a paler belly, the black mask over the eyes with white brows and muzzle, a dark stripe down the nose, rounded
white-rimmed ears, dark hand-like paws and a thick tail with black rings.

Built as the rat is (Tools/build_enemy_rat.py): the same bone names (so ACityRaccoon poses it as AEnemyRat poses the
rat), blended solids remeshed into one skin and weighted automatically, ears, eyes, nose and tail as separate pieces
weighted by hand; one material slot per colour region (the skeletal import does not carry vertex colour reliably).
Chuck's conventions: centimetres, facing +X (Blender +Y is his left), bones along +Y.
"""
from pathlib import Path
import math
import sys
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'SourceAssets' / 'Enemies' / 'Raccoon'
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
for block in (bpy.data.meshes, bpy.data.metaballs, bpy.data.armatures):
    for item in list(block): block.remove(item)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'; scene.unit_settings.scale_length = .01
FBX = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False,
           primary_bone_axis='Y', secondary_bone_axis='X', use_armature_deform_only=False,
           mesh_smooth_type='FACE')

# ------------------------------------------------------------ skeleton (the rat's bone names)
BONES = {   # name: (head, tail, parent)
    'pelvis': ((-14., 0, 25.), (-4., 0, 25.5), None),
    'spine': ((-4., 0, 25.5), (8., 0, 23.5), 'pelvis'),
    'chest': ((8., 0, 23.5), (16., 0, 22.5), 'spine'),
    'neck': ((16., 0, 22.5), (21., 0, 23.5), 'chest'),
    'head': ((21., 0, 23.5), (32., 0, 20.), 'neck'),
}
for side, y in (('L', 1.), ('R', -1.)):
    BONES[f'arm_{side}'] = ((12., 5.5 * y, 19.), (13., 6. * y, 10.), 'chest')
    BONES[f'forearm_{side}'] = ((13., 6. * y, 10.), (14., 6. * y, 2.4), f'arm_{side}')
    BONES[f'hand_{side}'] = ((14., 6. * y, 2.4), (17.8, 6. * y, 1.), f'forearm_{side}')
    BONES[f'thigh_{side}'] = ((-13., 6.5 * y, 21.), (-8., 7. * y, 12.), 'pelvis')
    BONES[f'shin_{side}'] = ((-8., 7. * y, 12.), (-14., 7. * y, 3.), f'thigh_{side}')
    BONES[f'foot_{side}'] = ((-14., 7. * y, 3.), (-6., 7. * y, 1.), f'shin_{side}')
TAIL = [f'tail_{i}' for i in range(6)]
tail_pts = [Vector((-21. - 5. * i, 0, 23. - 1.7 * i - .1 * i * i)) for i in range(7)]
for i, name in enumerate(TAIL):
    BONES[name] = (tuple(tail_pts[i]), tuple(tail_pts[i + 1]), 'pelvis' if i == 0 else TAIL[i - 1])

arm = bpy.data.armatures.new('Raccoon')
rig = bpy.data.objects.new('SK_Raccoon_Rig', arm); scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig; rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for name, (h, t, _) in BONES.items():
    eb = arm.edit_bones.new(name); eb.head, eb.tail, eb.roll = h, t, 0.
for name, (_, _, parent) in BONES.items():
    if parent: arm.edit_bones[name].parent = arm.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')

# ------------------------------------------------------------ body
blobs = []


def ellipsoid(center, radii, along=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=28, ring_count=16, radius=1., location=center)
    o = bpy.context.object; o.scale = radii
    if along is not None:
        o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector((1, 0, 0)).rotation_difference(along)
    blobs.append(o)


def limb(a, b, r):
    a, b = Vector(a), Vector(b)
    ellipsoid((a + b) / 2, ((b - a).length / 2 + r * .8, r, r), (b - a).normalized())


ellipsoid((-3., 0, 23.), (17., 10., 9.5))            # barrel
ellipsoid((9., 0, 21.5), (9., 8.5, 8.))              # shoulders
ellipsoid((-13., 0, 24.), (9.5, 9.5, 9.))            # rump, higher than the shoulders
for y in (6.5, -6.5):
    ellipsoid((-11., y, 18.), (8., 4.5, 7.5))        # haunches
    ellipsoid((23., y * .68, 22.), (3.8, 3.2, 3.6))  # cheek ruffs
ellipsoid((22., 0, 24.), (6.5, 6.4, 5.5))            # skull
limb((24., 0, 23.), (31.4, 0, 20.4), 2.5)            # muzzle
for side in 'LR':
    for bone, r in (('arm', 3.2), ('forearm', 2.3), ('hand', 1.7), ('thigh', 4.1), ('shin', 2.6), ('foot', 1.8)):
        limb(BONES[f'{bone}_{side}'][0], BONES[f'{bone}_{side}'][1], r)
bpy.ops.object.select_all(action='DESELECT')
for o in blobs: o.select_set(True)
bpy.context.view_layer.objects.active = blobs[0]
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.join()
body = bpy.context.view_layer.objects.active; body.name = 'SK_Raccoon'
body.data.remesh_voxel_size = .55
bpy.ops.object.voxel_remesh()
smooth = body.modifiers.new('Blend joins', 'SMOOTH'); smooth.factor = .6; smooth.iterations = 10
bpy.ops.object.modifier_apply(modifier=smooth.name)
dec = body.modifiers.new('Budget', 'DECIMATE'); dec.ratio = .35
bpy.ops.object.modifier_apply(modifier=dec.name)
bpy.ops.object.shade_smooth()
bpy.ops.object.select_all(action='DESELECT'); body.select_set(True); rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.parent_set(type='ARMATURE_AUTO')


# ------------------------------------------------------------ parts
def part(name, verts, faces, bone_weights):
    data = bpy.data.meshes.new(name); data.from_pydata(verts, [], faces); data.update()
    obj = bpy.data.objects.new(name, data); scene.collection.objects.link(obj)
    for i, v in enumerate(verts):
        for bone, w in bone_weights(Vector(v)).items():
            group = obj.vertex_groups.get(bone) or obj.vertex_groups.new(name=bone)
            group.add([i], w, 'REPLACE')
    for p in data.polygons: p.use_smooth = True
    return obj


def sphere(center, radius, rings=8, segs=12, scale=(1, 1, 1)):
    verts, faces = [], []
    for i in range(rings + 1):
        th = math.pi * i / rings
        for j in range(segs):
            ph = math.tau * j / segs
            verts.append((center[0] + radius * scale[0] * math.sin(th) * math.cos(ph),
                          center[1] + radius * scale[1] * math.sin(th) * math.sin(ph),
                          center[2] + radius * scale[2] * math.cos(th)))
    for i in range(rings):
        for j in range(segs):
            a, b = i * segs + j, i * segs + (j + 1) % segs
            faces.append((a, b, b + segs, a + segs))
    return verts, faces


head_only = lambda v: {'head': 1.}
pieces = []
EAR_BASE = {}
for side, y in (('L', 1.), ('R', -1.)):
    # Ear: a rounded, slightly cupped leaf standing up and out behind the eye.
    base = Vector((19.6, 3.7 * y, 28.))
    EAR_BASE[side] = base
    verts, faces = [], []
    for i in range(7):
        for j in range(11):
            u, v = i / 6, j / 10
            a = math.pi * (v - .5)
            r = 2.5 * math.sin(math.pi * (.12 + .88 * u)) ** .45
            p = base + Vector((-.4 * u, 1.1 * u * y, 3.9 * u)) + Vector((r * math.sin(a), .45 * y * (1 - math.cos(a)) * r, r * math.cos(a) * .2))
            verts.append(tuple(p))
    for i in range(6):
        for j in range(10):
            a, b = i * 11 + j, i * 11 + j + 1
            faces.append((a, b, b + 11, a + 11)); faces.append((a + 11, b + 11, b, a))
    pieces.append(part(f'Ear_{side}', verts, faces, head_only))
    v, f = sphere((27.2, 3.05 * y, 24.3), .95)
    pieces.append(part(f'Eye_{side}', v, f, head_only))
v, f = sphere((31.7, 0, 20.4), 1.05, scale=(1, 1.15, .85))
pieces.append(part('Nose', v, f, head_only))
# Tail: a thick, bushy, rounded-tipped tube along the tail bones.
verts, faces = [], []
rings, segs = 36, 12
for i in range(rings + 1):
    u = i / rings
    k = min(5, int(u * 6)); w = u * 6 - k
    c = tail_pts[k].lerp(tail_pts[k + 1], w) if k < 6 else tail_pts[6]
    r = (3.6 + 2.4 * math.sin(math.pi * min(1., u * 1.6)) ** .7) * (1 - u ** 6) ** .5 + .05
    for j in range(segs):
        a = math.tau * j / segs
        verts.append((c.x, c.y + r * math.cos(a), c.z + r * math.sin(a)))
for i in range(rings):
    for j in range(segs):
        a, b = i * segs + j, i * segs + (j + 1) % segs
        faces.append((a, b, b + segs, a + segs))
TAIL_X0, TAIL_STEP = -21., 5.
def tail_weights(v):
    t = min(5.999, max(0., (TAIL_X0 - v.x) / TAIL_STEP))
    k = int(t); w = t - k
    out = {TAIL[k]: 1 - w}
    if k + 1 < 6: out[TAIL[k + 1]] = w
    elif v.x > TAIL_X0 - 2.: out = {'pelvis': 1.}
    return out
pieces.append(part('Tail', verts, faces, tail_weights))

bpy.ops.object.select_all(action='DESELECT')
for p in pieces: p.select_set(True)
body.select_set(True); bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
body = bpy.context.view_layer.objects.active

# ------------------------------------------------------------ fur colour (regions)
FUR = (.115, .105, .095); BACK = (.065, .06, .055); BELLY = (.20, .185, .165)
MASK = (.012, .011, .011); WHITE = (.50, .48, .45); PAW = (.03, .027, .025)
EYE = (.004, .004, .004); RING = (.016, .015, .014); TAILL = (.19, .17, .145)
col = body.data.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')
vgroups = {g.index: g.name for g in body.vertex_groups}


def region(p, n, names):
    if any(k.startswith('tail') for k in names) and p.x < TAIL_X0 - 1.:
        u = (TAIL_X0 - p.x) / (6 * TAIL_STEP)
        return RING if (u * 5.5 + .15) % 1. < .42 or u > .9 else TAILL
    if p.x > 31.1 and abs(p.y) < 1.4 and p.z < 21.3: return MASK                      # nose
    if abs(p.x - 27.2) < 1.05 and abs(abs(p.y) - 3.05) < 1.05 and abs(p.z - 24.3) < 1.05 and n.x > -.2: return EYE
    for b in EAR_BASE.values():                                                        # ears: white rims
        d = p - b
        if d.z > -.3 and abs(d.x) < 3.5 and d.length < 6.:
            return WHITE if d.z > 3.1 or abs(d.x) > 2.1 else BACK
    if p.x > 21.:
        if abs(p.y) > 1.3 and abs(p.z - 24.1) < 2.1 and 23.8 < p.x < 29.6: return MASK   # the mask round the eyes
        if abs(p.y) <= 1.3 and p.z > 22.3 and 24.5 < p.x < 30.6: return MASK              # the stripe down the nose
        if p.z > 26.1 and 23. < p.x < 28.5 and abs(p.y) > .9: return WHITE               # the brows
        if p.x > 27.6 and p.z < 22.4: return WHITE                                       # the muzzle
        if p.x < 26. and abs(p.y) > 3.6 and p.z < 23.: return WHITE                      # the cheek ruffs
    if p.z < 3.6: return PAW
    if n.z < -.45 and p.z < 20.: return BELLY
    return BACK if n.z > .55 else FUR


for poly in body.data.polygons:
    for li in poly.loop_indices:
        v = body.data.vertices[body.data.loops[li].vertex_index]
        names = {vgroups[g.group]: g.weight for g in v.groups if g.weight > .3}
        col.data[li].color = (*region(v.co, v.normal, names), 1.)
SLOTS = {FUR: 'Fur', BACK: 'Back', BELLY: 'Belly', MASK: 'Mask', WHITE: 'White', PAW: 'Paw', EYE: 'Eye', RING: 'Ring', TAILL: 'TailLight'}
names = list(dict.fromkeys(SLOTS.values()))
body.data.materials.clear()
for n in names: body.data.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
for poly in body.data.polygons:
    c = tuple(round(x, 4) for x in col.data[poly.loop_indices[0]].color[:3])
    key = next((k for k in SLOTS if tuple(round(x, 4) for x in k) == c), FUR)
    poly.material_index = names.index(SLOTS[key])

# ------------------------------------------------------------ export
bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True); body.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.export_scene.fbx(filepath=str(OUT / 'SK_Raccoon.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'},
                         bake_anim=False, colors_type='LINEAR', **FBX)
dims = body.dimensions
print('CHUCK_RACCOON_READY', f'verts={len(body.data.vertices)}', f'tris={sum(len(p.vertices) - 2 for p in body.data.polygons)}',
      f'size=({dims.x:.1f},{dims.y:.1f},{dims.z:.1f})', f'bones={len(BONES)}', f'slots={len(names)}')

if '--review' in sys.argv:
    review = sys.argv[sys.argv.index('--review') + 1]
    bpy.ops.mesh.primitive_plane_add(size=600)
    bpy.ops.mesh.primitive_cylinder_add(radius=.8, depth=65, location=(0, 40, 32.5))   # Chuck's height
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); scene.collection.objects.link(cam)
    scene.camera = cam
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.color_type = 'VERTEX'; scene.display.shading.light = 'STUDIO'
    scene.render.resolution_x, scene.render.resolution_y = 1200, 800
    for tag, loc, rot, lens in (('side', (70, -110, 40), (78, 0, 32), 40), ('face', (70, -28, 30), (84, 0, 72), 60)):
        cam.location = loc; cam.rotation_euler = tuple(math.radians(a) for a in rot); cam.data.lens = lens
        scene.render.filepath = review.replace('.png', f'_{tag}.png'); bpy.ops.render.render(write_still=True)
    print('CHUCK_RACCOON_REVIEW', review)
