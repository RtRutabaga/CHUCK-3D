"""Blender 4.5.14: the sewer's radioactive alligator (docs/regions/CITY.md "Hazards and creatures", S4; the 2D game's
crocodile: "much larger than Chuck and visually credible in an urban sewer").

blender --background --python Tools/build_city_alligator.py [-- --review out.png]
  -> SourceAssets/Enemies/Alligator/SK_Alligator.fbx (skinned, no clips: the runtime poses it, ACityAlligator)

An American alligator at 3.2 m nose to tail tip (about five times Chuck's 65 cm), in the high walk: belly 10 cm off the
floor, back 40 cm up, legs sprawled to the sides. A broad rounded snout, the skull's raised eye bumps and nostril bump,
the lower jaw a separate piece hinged under the skull (it opens), a row of teeth along each jaw's edge, rows of raised
scutes down the back joining into the tail's double crest, the tail flattened side to side. Dark olive-black hide, a pale
yellowed belly, and the radiation: glowing green eyes and faint green patches in the flanks' scales (slot Glow).

Built as the raccoon is (Tools/build_city_raccoon.py): ellipsoids voxel-remeshed into one skin and weighted
automatically, the jaw, teeth and eyes as separate pieces weighted by hand; one material slot per colour region.
Centimetres, facing +X, bones along +Y (the FBX settings below).
"""
from pathlib import Path
import math
import sys
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'SourceAssets' / 'Enemies' / 'Alligator'
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
for block in (bpy.data.meshes, bpy.data.metaballs, bpy.data.armatures):
    for item in list(block): block.remove(item)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'; scene.unit_settings.scale_length = .01
FBX = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False,
           primary_bone_axis='Y', secondary_bone_axis='X', use_armature_deform_only=False,
           mesh_smooth_type='FACE')

# ------------------------------------------------------------ skeleton
BONES = {   # name: (head, tail, parent)
    'pelvis': ((-45., 0, 24.), (-20., 0, 25.), None),
    'spine': ((-20., 0, 25.), (25., 0, 25.), 'pelvis'),
    'chest': ((25., 0, 25.), (62., 0, 24.), 'spine'),
    'neck': ((62., 0, 24.), (92., 0, 23.), 'chest'),
    'head': ((92., 0, 23.), (150., 0, 19.), 'neck'),
    'jaw': ((96., 0, 17.), (148., 0, 13.), 'head'),
}
for side, y in (('L', 1.), ('R', -1.)):
    BONES[f'arm_{side}'] = ((52., 17. * y, 20.), (56., 32. * y, 15.), 'chest')
    BONES[f'forearm_{side}'] = ((56., 32. * y, 15.), (58., 35. * y, 3.5), f'arm_{side}')
    BONES[f'hand_{side}'] = ((58., 35. * y, 3.5), (68., 39. * y, 1.), f'forearm_{side}')
    BONES[f'thigh_{side}'] = ((-40., 19. * y, 21.), (-37., 37. * y, 14.), 'pelvis')
    BONES[f'shin_{side}'] = ((-37., 37. * y, 14.), (-41., 40. * y, 3.5), f'thigh_{side}')
    BONES[f'foot_{side}'] = ((-41., 40. * y, 3.5), (-26., 45. * y, 1.), f'shin_{side}')
NT = 8
TAIL = [f'tail_{i}' for i in range(NT)]
tail_pts = [Vector((-45. - 16. * i, 0, 24. - 1.6 * i - .07 * i * i)) for i in range(NT + 1)]
for i, name in enumerate(TAIL):
    BONES[name] = (tuple(tail_pts[i]), tuple(tail_pts[i + 1]), 'pelvis' if i == 0 else TAIL[i - 1])

arm = bpy.data.armatures.new('Alligator')
rig = bpy.data.objects.new('SK_Alligator_Rig', arm); scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig; rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for name, (h, t, _) in BONES.items():
    eb = arm.edit_bones.new(name); eb.head, eb.tail, eb.roll = h, t, 0.
for name, (_, _, parent) in BONES.items():
    if parent: arm.edit_bones[name].parent = arm.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')

# ------------------------------------------------------------ body (without the lower jaw)
blobs = []


def ellipsoid(center, radii, along=None, into=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=14, radius=1., location=center)
    o = bpy.context.object; o.scale = radii
    if along is not None:
        o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = Vector((1, 0, 0)).rotation_difference(along)
    (blobs if into is None else into).append(o)


def limb(a, b, r, flat=1., into=None):
    a, b = Vector(a), Vector(b)
    ellipsoid((a + b) / 2, ((b - a).length / 2 + r * .8, r, r * flat), (b - a).normalized(), into)


ellipsoid((5., 0, 24.), (62., 28.5, 13.5))              # the barrel
ellipsoid((48., 0, 23.), (22., 23., 11.5))            # the shoulders
ellipsoid((-33., 0, 23.5), (20., 23., 12.))           # the hips
ellipsoid((-5., 0, 15.), (48., 24., 7.))              # the belly's flat underside
ellipsoid((78., 0, 22.5), (22., 19.5, 10.5))            # the neck
ellipsoid((102., 0, 22.), (17., 14.5, 7.2))           # the skull
for y in (6.8, -6.8):
    ellipsoid((101., y, 27.), (5., 4., 3.4))          # the eye bumps
for i in range(9):                                     # the snout: broad, rounded, a little flatter toward its tip
    u = i / 8
    ellipsoid((110. + 37. * u, 0, 20.5 - 2.5 * u), (7., 12. - 3.6 * u, 4.6 - 1.1 * u))
ellipsoid((146.5, 0, 19.6), (3., 4.4, 2.6))           # the nostril bump
# the tail: flattened side to side, tapering
for i in range(26):
    u = i / 25
    k = min(NT - 1, int(u * NT)); w = u * NT - k
    c = tail_pts[k].lerp(tail_pts[k + 1], w)
    ellipsoid(tuple(c), (8., 15. * (1 - u) ** .9 + 1.6, 12. * (1 - u) ** .8 + 2.5))
# the scutes: paired rows down the back, joining into the tail's double crest, then one
for x in range(-36, 66, 7):
    for y in (5., 11., 17.):
        if y > 11. and not (-25 < x < 50): continue
        h = 36.5 - .0008 * (x - 5) ** 2 - (y - 5.) * .45
        for s in (1., -1.):
            ellipsoid((x, y * s, h), (2.8, 2.1, 2.3))
for i in range(24):
    u = i / 23
    k = min(NT - 1, int(u * NT)); w = u * NT - k
    c = tail_pts[k].lerp(tail_pts[k + 1], w)
    top = c.z + 12. * (1 - u) ** .8 + 2.
    for s in ((1., -1.) if u < .55 else (0.,)):
        ellipsoid((c.x, s * 4.5 * (1 - u), top), (3., 1.4, 3.4 * (1 - .5 * u)))
for side in 'LR':
    for bone, r, flat in (('arm', 6., 1.), ('forearm', 4.6, 1.), ('hand', 4., .45), ('thigh', 8.5, 1.), ('shin', 5.8, 1.), ('foot', 4.6, .45)):
        limb(BONES[f'{bone}_{side}'][0], BONES[f'{bone}_{side}'][1], r, flat)
    y = 1. if side == 'L' else -1.
    for k in range(4):   # the toes splayed
        limb((66., (39. + (k - 1.5) * 2.2) * y, 1.2), (73., (42. + (k - 1.5) * 4.) * y, .9), 1.5, .6)
        limb((-27., (45. + (k - 1.5) * 2.4) * y, 1.2), (-18., (48. + (k - 1.5) * 4.5) * y, .9), 1.7, .6)


def fuse(objs, name, voxel, ratio):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active; o.name = name
    o.data.remesh_voxel_size = voxel
    bpy.ops.object.voxel_remesh()
    sm = o.modifiers.new('Blend joins', 'SMOOTH'); sm.factor = .6; sm.iterations = 14
    bpy.ops.object.modifier_apply(modifier=sm.name)
    dec = o.modifiers.new('Budget', 'DECIMATE'); dec.ratio = ratio
    bpy.ops.object.modifier_apply(modifier=dec.name)
    bpy.ops.object.shade_smooth()
    return o


body = fuse(blobs, 'SK_Alligator', .9, .18)
bpy.ops.object.select_all(action='DESELECT'); body.select_set(True); rig.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.parent_set(type='ARMATURE_AUTO')
# the head's skin rigid on the head (the automatic weights let the neck pull at the snout)
hg = body.vertex_groups.get('head')
for v in body.data.vertices:
    if v.co.x > 96.:
        for g in list(v.groups): body.vertex_groups[g.group].remove([v.index])
        hg.add([v.index], 1., 'REPLACE')

# ------------------------------------------------------------ the lower jaw (its own piece, on the jaw bone)
jaw_blobs = []
for i in range(10):
    u = i / 9
    ellipsoid((99. + 47. * u, 0, 14.5 - 2.6 * u), (6.5, 11.6 - 3.8 * u, 3.4 - .9 * u), into=jaw_blobs)
ellipsoid((97., 0, 16.), (9., 12.5, 4.), into=jaw_blobs)
jaw = fuse(jaw_blobs, 'Jaw', .7, .3)


def part(name, verts, faces, bone_weights):
    data = bpy.data.meshes.new(name); data.from_pydata(verts, [], faces); data.update()
    obj = bpy.data.objects.new(name, data); scene.collection.objects.link(obj)
    for i, v in enumerate(verts):
        for bone, w in bone_weights(Vector(v)).items():
            group = obj.vertex_groups.get(bone) or obj.vertex_groups.new(name=bone)
            group.add([i], w, 'REPLACE')
    for p in data.polygons: p.use_smooth = True
    return obj


def weight_all(obj, bone):
    g = obj.vertex_groups.new(name=bone); g.add([v.index for v in obj.data.vertices], 1., 'REPLACE')


weight_all(jaw, 'jaw')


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


def cone(base, tip, r, segs=6):
    base, tip = Vector(base), Vector(tip)
    ax = (tip - base).normalized()
    u = ax.orthogonal().normalized(); v = ax.cross(u)
    verts = [tuple(base + (u * math.cos(math.tau * j / segs) + v * math.sin(math.tau * j / segs)) * r) for j in range(segs)] + [tuple(tip)]
    faces = [(j, (j + 1) % segs, segs) for j in range(segs)] + [tuple(reversed(range(segs)))]
    return verts, faces


pieces = []
on = lambda b: (lambda v: {b: 1.})
for side, y in (('L', 1.), ('R', -1.)):
    v, f = sphere((102.8, 6.9 * y, 28.4), 1.9, scale=(1., .8, .75))
    pieces.append(part(f'Eye_{side}', v, f, on('head')))
# the teeth: upper along the snout's edge pointing down, lower along the jaw's pointing up (interlocking, as an alligator's
# upper teeth show over the closed lower jaw)
T_UP, T_LO = [], []
for i in range(15):
    u = i / 14
    x = 106. + 39. * u
    half = 12. - 3.6 * (u * 37. / 37.) - 1.
    for s in (1., -1.):
        v, f = cone((x, s * (half - .6), 17.4 - 2.2 * u), (x + .4, s * (half - .3), 13.6 - 2.2 * u), .75 + .35 * math.sin(u * 9.))
        T_UP.append((v, f))
        if i % 2 == 0:
            v, f = cone((x + 1.5, s * (half - 1.6), 15.6 - 2.4 * u), (x + 1.5, s * (half - 1.3), 18.6 - 2.4 * u), .7)
            T_LO.append((v, f))


def merge(parts):
    V, F = [], []
    for v, f in parts:
        o = len(V); V += v; F += [tuple(i + o for i in face) for face in f]
    return V, F


v, f = merge(T_UP); pieces.append(part('TeethUp', v, f, on('head')))
v, f = merge(T_LO); pieces.append(part('TeethLo', v, f, on('jaw')))
jaw_parts = [p for p in pieces if p.name == 'TeethLo']
bpy.ops.object.select_all(action='DESELECT')
for p in pieces: p.select_set(True)
jaw.select_set(True); body.select_set(True); bpy.context.view_layer.objects.active = body
bpy.ops.object.join()
body = bpy.context.view_layer.objects.active

# ------------------------------------------------------------ colour regions
HIDE = (.032, .042, .026); SCUTE = (.018, .024, .015); BELLY = (.24, .22, .14); EYE = (.3, 1., .2)
TOOTH = (.62, .57, .44); MOUTH = (.3, .12, .1); GLOW = (.2, .9, .15)
col = body.data.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')
vgroups = {g.index: g.name for g in body.vertex_groups}


def region(p, n, names):
    if 'head' in names and abs(p.x - 102.8) < 2.4 and abs(abs(p.y) - 6.9) < 2.4 and p.z > 26.: return EYE
    if names.get('jaw', 0) > .9 and p.z > 15.5 and n.z > .3 and abs(p.y) < 9.: return MOUTH   # inside the lower jaw
    if ('jaw' in names or 'head' in names) and p.z < 19.5 and p.x > 105. and n.z < -.6 and 'jaw' not in names: return MOUTH
    if n.z < -.45 and p.z < 18.: return BELLY
    if n.z > .55 and abs(p.y) < 20.: return SCUTE
    # the radiation: faint green patches in the flanks' scales
    if -.35 < n.z < .55 and p.x < 90.:
        g = math.sin(p.x * .21 + p.z * .9) * math.sin(p.x * .07 - p.z * .4 + abs(p.y) * .13)
        if g > .8: return GLOW
    return HIDE


teeth_idx = set()
for p in body.data.polygons:
    pass
for poly in body.data.polygons:
    for li in poly.loop_indices:
        v = body.data.vertices[body.data.loops[li].vertex_index]
        names = {vgroups[g.group]: g.weight for g in v.groups if g.weight > .3}
        col.data[li].color = (*region(v.co, v.normal, names), 1.)
SLOTS = {HIDE: 'Hide', SCUTE: 'Scute', BELLY: 'Belly', EYE: 'Eye', TOOTH: 'Tooth', MOUTH: 'Mouth', GLOW: 'Glow'}
names = list(dict.fromkeys(SLOTS.values()))
body.data.materials.clear()
for n in names: body.data.materials.append(bpy.data.materials.get(n) or bpy.data.materials.new(n))
# the teeth: the small separate cone pieces (few vertices per island) are tooth white
import bmesh
bm = bmesh.new(); bm.from_mesh(body.data); bm.faces.ensure_lookup_table()
seen = set()
for f in bm.faces:
    if f.index in seen: continue
    stack, island = [f], []
    while stack:
        g = stack.pop()
        if g.index in seen: continue
        seen.add(g.index); island.append(g.index)
        for e in g.edges:
            for h in e.link_faces:
                if h.index not in seen: stack.append(h)
    if len(island) <= 8: teeth_idx.update(island)
bm.free()
for poly in body.data.polygons:
    if poly.index in teeth_idx:
        poly.material_index = names.index('Tooth'); continue
    c = tuple(round(x, 4) for x in col.data[poly.loop_indices[0]].color[:3])
    key = next((k for k in SLOTS if tuple(round(x, 4) for x in k) == c), HIDE)
    poly.material_index = names.index(SLOTS[key])

# ------------------------------------------------------------ export
bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True); body.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.export_scene.fbx(filepath=str(OUT / 'SK_Alligator.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'},
                         bake_anim=False, colors_type='LINEAR', **FBX)
dims = body.dimensions
counts = {n: 0 for n in names}
for poly in body.data.polygons: counts[names[poly.material_index]] += 1
print('CHUCK_ALLIGATOR_READY', f'verts={len(body.data.vertices)}', f'tris={sum(len(p.vertices) - 2 for p in body.data.polygons)}',
      f'size=({dims.x:.1f},{dims.y:.1f},{dims.z:.1f})', f'bones={len(BONES)}', 'slots=' + ','.join(f'{k}:{v}' for k, v in counts.items()))

if '--review' in sys.argv:
    review = sys.argv[sys.argv.index('--review') + 1]
    bpy.ops.mesh.primitive_plane_add(size=1200)
    bpy.ops.mesh.primitive_cylinder_add(radius=6, depth=65, location=(40, 90, 32.5))   # Chuck's height
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); scene.collection.objects.link(cam)
    scene.camera = cam
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.color_type = 'VERTEX'; scene.display.shading.light = 'STUDIO'
    scene.render.resolution_x, scene.render.resolution_y = 1200, 800
    for tag, loc, rot, lens in (('side', (0, -420, 140), (72, 0, 0), 32), ('face', (260, -150, 80), (76, 0, 60), 45), ('top', (0, 0, 520), (0, 0, 0), 30)):
        cam.location = loc; cam.rotation_euler = tuple(math.radians(a) for a in rot); cam.data.lens = lens
        scene.render.filepath = review.replace('.png', f'_{tag}.png'); bpy.ops.render.render(write_still=True)
    print('CHUCK_ALLIGATOR_REVIEW', review)
