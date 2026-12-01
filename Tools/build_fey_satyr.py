"""The maze's marble satyrs (Claude, 2026-11-23): SMK's public-domain scan of the Medici Faun (KAS460; Tools/Fetch-FeySatyr.ps1)
cut down to game meshes. Blender 4.5.14, run in the background:

    blender -b -P Tools/build_fey_satyr.py

The scan's faun laughs (a broad grin, the cheeks raised). The user (2026-11-23): smiling statues along the way through, frowning
ones in the dead ends, real satyrs rather than cartoon heads. So two meshes from the one scan:

  SM_FeySatyr       the faun as he is, grinning.
  SM_FeySatyrFrown  the same faun with his face re-carved to a scowl: the mouth's corners drawn well down and its middle up, the
                    lips pressed toward each other, the inner ends of the brows pulled down and together, the raised cheeks let down.
                    Landmarks were read off an orthographic render of the face (camera below); each is found on the surface along
                    its camera ray, and the vertices round it are moved with a smooth falloff.

(2026-11-30, the user: "take the maze statues and give them actual satyr goat legs (while still being marble)".) Both are
given goat's legs in the faun's own stance (goatify): the scan's human legs are cut away from the upper thigh down (the tree
stump, the base and the block under his raised foot kept); in their place, on joints set out from the scan's own legs, shaggy
thighs whose fur is carved in long locks down past the knee, the knee forward, the hock high and back, a slim cannon and a
cloven hoof standing where his foot stood. The thighs reach up into the hips, so the fur covers the groin.
(2026-12-01, the user: "have the goat legs go all the way to the hips".) The scan's own hips, groin and buttocks are carved
into the same fur from a ragged line about the waist (HIP_TOP), so he is goat from the waist down; the legs are subdivided
finer (4 levels) so their fur meets the hips' without a hem. No sash: the ragged waist reads well without one.

Each: stood on the origin, 141.5 cm tall (the cast's height), about 90,000 triangles (70,000 before the goat legs) with the head and the legs' fur kept denser (its expression
must read), written to SourceAssets/Props/Feywild/Satyr/<name>.fbx (metres), with review renders of the face beside it.
"""
import math
from pathlib import Path

import bpy
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[1]
FOLDER = ROOT / 'SourceAssets/Props/Feywild/Satyr'
STL = FOLDER / 'Source/KAS460_small.stl'
HEIGHT = 141.5
TRIS = 90000   # (2026-11-30: was 70,000; the goat legs' carved fur needs its share)

# The face camera (scan units, Z up; the scan's own frame): orthographic, 26 units across 800 px.
CAM_LOC = Vector((17.429, -39.994, 83.617))
CAM_RIGHT = Vector((0.9594, -0.2822, 0.0))
CAM_UP = Vector((-0.1278, -0.4344, 0.8916))
CAM_FWD = Vector((0.2516, 0.8554, 0.4528))
PX = 26.0 / 800.0
HEAD = Vector((32.52, 11.33, 110.79))

# (pixel x, pixel y, move along the face's right, up and out, cm in the scan's units, falloff radius)
NOSE = (405, 362, 1.1)   # its tip (pixel x, y) and how far round it is held still
# (the face is about 8 units across: these are fractions of a centimetre)
FROWN = [
    (295, 370, 0.20, -1.05, -0.10, 1.05),    # the mouth's left corner: down, a little in
    (492, 404, -0.10, -0.70, 0.00, 0.70),   # its right corner (the face turns away on this side: smaller)
    (410, 412, 0.00, 0.44, 0.00, 0.88),       # its middle: up, the upper lip pressed down onto it
    (405, 452, 0.00, 0.60, 0.16, 1.00),       # the lower lip and chin: up, pouting
    (340, 335, 0.00, -0.60, -0.30, 1.12),     # the raised left cheek let down
    (495, 352, 0.00, -0.40, -0.20, 0.80),     # and the right
    (385, 258, 0.30, -0.90, 0.16, 0.88),    # the left brow's inner end: down and in
    (455, 276, -0.30, -0.90, 0.16, 0.88),   # the right brow's inner end
    (300, 222, 0.00, 0.30, 0.00, 1.00),       # the left brow's outer end: a little up (the slant of a scowl)
    (550, 292, 0.00, 0.30, 0.00, 1.00),       # the right brow's outer end
]


def load():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.stl_import(filepath=str(STL))
    ob = bpy.context.selected_objects[0]
    bpy.context.view_layer.objects.active = ob
    return ob


def scowl(ob):
    me = ob.data
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
    tree = BVHTree.FromBMesh(bm)
    moves = []
    for px, py, dr, du, do, rad in FROWN:
        o = CAM_LOC + CAM_RIGHT * ((px - 400) * PX) + CAM_UP * ((400 - py) * PX)
        hit, nrm, idx, dist = tree.ray_cast(o, CAM_FWD, 200.)
        if hit is None: raise RuntimeError(f'landmark ({px}, {py}) missed the face')
        moves.append((hit, CAM_RIGHT * dr + CAM_UP * du - CAM_FWD * do, rad))
        print('CHUCK_SATYR_LANDMARK (%d,%d) at %s' % (px, py, tuple(round(x, 2) for x in hit)))
    near = [v for v in bm.verts if (v.co - HEAD).length < 16.]
    shift = {v.index: Vector() for v in near}
    for at, mv, rad in moves:
        t0 = (at - CAM_LOC).dot(CAM_FWD)
        for v in near:
            d = (v.co - at).length
            # only the surface at the landmark's own depth (not the face's far edge behind it, which made spikes)
            if d < rad * 2.2: shift[v.index] += mv * math.exp(-(d / rad) ** 2) * math.exp(-(((v.co - CAM_LOC).dot(CAM_FWD) - t0) / .9) ** 2)
    # the nose stays as it is (the cheeks' and mouth's moves dragged its tip into a beak)
    o = CAM_LOC + CAM_RIGHT * ((NOSE[0] - 400) * PX) + CAM_UP * ((400 - NOSE[1]) * PX)
    tip = tree.ray_cast(o, CAM_FWD, 200.)[0]
    if tip is None: raise RuntimeError('the nose missed the face')
    for v in near: v.co += shift[v.index] * (1. - math.exp(-((v.co - tip).length / NOSE[2]) ** 2))
    bm.to_mesh(me); bm.free(); me.update()


# The goat's legs (2026-11-30). In the finished statue's frame (cm, feet on the origin, facing -Y): the scan's legs, found
# from slices of it, stand at (his right) x -7..-17 with the foot raised on the foot-clapper on its block (top about 17.5 cm), (his left) x 1..14 with
# the foot on the base (its top about 6 cm; the cut goes down to 6.4 so none of his toes are left); the tree stump is from x 16 out; the hips meet at about 70 cm.
LEGS = (
    # (the region of the scan's leg to cut away: x range, z range), the joints (x, y, z, radius) from the hip down, the hoof's floor
    ((-40., 0.), (17.5, 64.), [(-9., 2., 77., 9.4), (-10.5, -1., 70., 9.), (-12.5, -4., 61., 7.8), (-15., -8., 50., 5.3), (-15., -2.5, 41., 4.3),
                               (-14.5, 5., 31.5, 3.), (-14.2, 2.5, 24., 2.1), (-14., -.5, 20.5, 2.2)], 17.5),
    ((0., 14.), (6.4, 64.), [(7., 3., 77., 9.4), (7.5, .5, 70., 9.), (8., -2.5, 61., 7.8), (7., -6.5, 48., 5.3), (7.8, -.5, 38.5, 4.3),
                             (9., 8.5, 27.5, 3.), (8.7, 5.5, 17., 2.1), (8.5, 2.5, 10.5, 2.2)], 6.4),
)
HIP_TOP = 89.   # the fur's top edge in front (cm; the navel is about 94, the hip crests about 90)


def goatify(ob):
    import bmesh as _bm
    me = ob.data
    bm = _bm.new(); bm.from_mesh(me)
    cut = [f for f in bm.faces if any(all(x0 <= v.co.x < x1 and z0 < v.co.z < z1 for v in f.verts) for (x0, x1), (z0, z1), _, _ in LEGS)]
    _bm.ops.delete(bm, geom=cut, context='FACES')
    loose = [v for v in bm.verts if not v.link_faces]
    _bm.ops.delete(bm, geom=loose, context='VERTS')
    bm.to_mesh(me); bm.free(); me.update()
    print('CHUCK_SATYR_LEGS_CUT faces=%d' % len(cut))
    # the fur's locks: a noise drawn out downward (its coordinates squeezed in height by an empty)
    tex = bpy.data.textures.new('FurLocks', 'CLOUDS'); tex.noise_scale = 1.1; tex.noise_depth = 3; tex.noise_basis = 'IMPROVED_PERLIN'
    bpy.ops.object.empty_add(location=(0, 0, 0)); squeeze = bpy.context.object; squeeze.scale = (1., 1., 4.5)
    tex2 = bpy.data.textures.new('FurTufts', 'CLOUDS'); tex2.noise_scale = .45; tex2.noise_depth = 1
    # (2026-12-01, the user: "have the goat legs go all the way to the hips".) The scan's own hips, groin and buttocks are
    # carved into the same fur, from a ragged line about the waist (a little higher behind) down to where the legs join; the
    # scan is dense there (edges about 0.4 cm), so the locks are displaced into its own surface and it stays one with the
    # torso above. The hand by his left hip (x 18 and out) and the tree stump (x 16 and out, below 70) are left alone.
    g = ob.vertex_groups.new(name='HipFur')
    for v in me.vertices:
        x, y, z = v.co
        if z < 56. or x < -30. or x > (15. if z < 70. else 17.): continue
        top = HIP_TOP + .12 * max(0., y) + 1.4 * math.sin(x * .9 + y * .3) + .9 * math.sin(x * 2.3 - y * .7 + 1.)
        w = max(0., min(1., (top - z) / 3.5))
        if w > 0: g.add([v.index], w, 'REPLACE')
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    d = ob.modifiers.new('HipLocks', 'DISPLACE'); d.texture = tex; d.texture_coords = 'OBJECT'; d.texture_coords_object = squeeze
    d.strength = 4.2; d.mid_level = .2; d.vertex_group = 'HipFur'
    d2 = ob.modifiers.new('HipTufts', 'DISPLACE'); d2.texture = tex2; d2.texture_coords = 'LOCAL'; d2.strength = 1.4; d2.mid_level = .5; d2.vertex_group = 'HipFur'
    bpy.ops.object.modifier_apply(modifier='HipLocks'); bpy.ops.object.modifier_apply(modifier='HipTufts')
    ob.vertex_groups.remove(ob.vertex_groups['HipFur'])
    parts = []
    for li, (_, _, joints, floor) in enumerate(LEGS):
        hx, hy, _, _ = joints[-1]
        joints = joints + [(hx, hy - .8, floor + 2.4, 2.3)]   # (the pastern carried down into the hoof, so the two always meet)
        lm = bpy.data.meshes.new(f'GoatLeg{li}')
        lm.from_pydata([Vector(j[:3]) for j in joints], [(i, i + 1) for i in range(len(joints) - 1)], [])
        leg = bpy.data.objects.new(f'GoatLeg{li}', lm); bpy.context.collection.objects.link(leg)
        bpy.context.view_layer.objects.active = leg; bpy.ops.object.select_all(action='DESELECT'); leg.select_set(True)
        sk = leg.modifiers.new('Skin', 'SKIN')
        for i, j in enumerate(joints): lm.skin_vertices[0].data[i].radius = (j[3], j[3] * (1.08 if j[2] > 45. else 1.))
        lm.skin_vertices[0].data[0].use_root = True
        sub = leg.modifiers.new('Sub', 'SUBSURF'); sub.levels = sub.render_levels = 4   # (4, not 3: as fine as the scan's hips, so their fur meets without a hem)
        bpy.ops.object.modifier_apply(modifier='Skin'); bpy.ops.object.modifier_apply(modifier='Sub')
        # the fur: thick from the hip, thinning out past the knee (a weight by height), its locks long and hanging
        g = leg.vertex_groups.new(name='Fur')
        for v in lm.vertices:
            w = max(0., min(1., (v.co.z - 34.) / 12.))
            if w > 0: g.add([v.index], w, 'REPLACE')
        d = leg.modifiers.new('Locks', 'DISPLACE'); d.texture = tex; d.texture_coords = 'OBJECT'; d.texture_coords_object = squeeze
        d.strength = 4.2; d.mid_level = .22; d.vertex_group = 'Fur'
        d2 = leg.modifiers.new('Tufts', 'DISPLACE'); d2.texture = tex2; d2.texture_coords = 'LOCAL'; d2.strength = 1.4; d2.mid_level = .5; d2.vertex_group = 'Fur'
        bpy.ops.object.modifier_apply(modifier='Locks'); bpy.ops.object.modifier_apply(modifier='Tufts')
        parts.append(leg)
        # the cloven hoof: two toes side by side, pointing forward (-Y) and a little out, their soles on the floor
        hx, hy, hz, _ = joints[-1]
        for side in (-1., 1.):
            bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=1., location=(hx + side * 1.25, hy - 1.6, floor + 1.5))
            toe = bpy.context.object; toe.scale = (1.15, 2.4, 1.9); toe.rotation_euler = (math.radians(-12.), 0., math.radians(side * 6.))
            bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
            parts.append(toe)
        # (the pastern down into the hoof)
        bpy.ops.mesh.primitive_cone_add(vertices=20, radius1=2.9, radius2=2.2, depth=3.2, location=(hx, hy - 1., floor + 2.2))
        parts.append(bpy.context.object)
    bpy.data.objects.remove(squeeze, do_unlink=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.object.join()
    print('CHUCK_SATYR_GOAT_LEGS added tris=%d' % len(ob.data.polygons))


def finish(ob, name):
    me = ob.data
    # its feet on the origin, the cast's height
    s = HEIGHT / ob.dimensions.z
    for v in me.vertices: v.co *= s
    vs = [v.co for v in me.vertices]
    lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs))); hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    c = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
    for v in me.vertices: v.co -= c
    head = HEAD * s - c
    goatify(ob)
    # down to a game mesh, the head kept denser (a vertex group the decimation spares, inverted)
    g = ob.vertex_groups.new(name='Head')
    g.add([v.index for v in me.vertices if (v.co - head).length < 15. * s], 1., 'REPLACE')
    g.add([v.index for v in me.vertices if v.co.z < 95. and v.co.x < 17. and (v.co - head).length >= 15. * s], .8, 'REPLACE')   # (the goat legs' and hips' fur, mostly spared too)
    if len(me.polygons) > TRIS:
        m = ob.modifiers.new('Decimate', 'DECIMATE')
        m.ratio = TRIS / len(me.polygons); m.vertex_group = 'Head'; m.invert_vertex_group = True; m.vertex_group_factor = .85
        bpy.ops.object.modifier_apply(modifier=m.name)
    bpy.ops.object.shade_smooth()
    ob.name = name
    print('CHUCK_SATYR_GAME %s tris=%d dims=%s' % (name, len(me.polygons), tuple(round(x, 1) for x in ob.dimensions)))
    # review renders of the face (and the whole)
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_WORKBENCH'; sc.render.resolution_x = sc.render.resolution_y = 700
    sc.display.shading.light = 'STUDIO'; sc.display.shading.show_cavity = True
    bpy.ops.object.camera_add(); cam = bpy.context.object; sc.camera = cam; cam.data.type = 'ORTHO'
    for tag, loc, aim, scale in (('face', head - CAM_FWD * 60., head, 26. * s), ('whole', Vector((0, -400, 75)), Vector((0, 0, 75)), 170.),
                                 ('side', Vector((400, 0, 75)), Vector((0, 0, 75)), 170.), ('legs', Vector((-250, -300, 45)), Vector((0, 0, 40)), 95.)):
        cam.location = loc; cam.rotation_euler = (aim - loc).to_track_quat('-Z', 'Y').to_euler(); cam.data.ortho_scale = scale
        sc.render.filepath = str(FOLDER / f'{name}_review_{tag}.png'); bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam, do_unlink=True)
    # out in metres (Blender's unit; the importer makes centimetres of them, as for the other props)
    for v in me.vertices: v.co *= .01
    bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=str(FOLDER / f'{name}.fbx'), use_selection=True, global_scale=1.0, apply_unit_scale=True,
                             axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', add_leaf_bones=False)


ob = load(); finish(ob, 'SM_FeySatyr')
ob = load(); scowl(ob); finish(ob, 'SM_FeySatyrFrown')
print('CHUCK_SATYR_DONE')
