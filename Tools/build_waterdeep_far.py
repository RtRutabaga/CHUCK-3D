"""Far trees for Waterdeep's distant view (DockVista.cpp): a broad crown and a fir, a few hundred triangles each, their shade
baked into their own shape. Blender 4.5: --background --factory-startup --python Tools/build_waterdeep_far.py
Writes SourceAssets/Props/Waterdeep/Kit/SM_WdFar*.fbx, imported by Tools/import_waterdeep_kit.py."""
import bpy, random, math
from pathlib import Path
from mathutils import Vector, noise
OUT = Path(__file__).resolve().parents[1] / 'SourceAssets/Props/Waterdeep/Kit'


def wipe():
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.unit_settings.scale_length = .01


def blob(c, r, seed, squash=.82, sub=1):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=sub, radius=1, location=(0, 0, 0)); o = bpy.context.object
    for v in o.data.vertices:
        n = v.co.normalized(); k = 1 + .30 * noise.noise(n * 2.3 + Vector((seed, 0, 0))) + .16 * noise.noise(n * 5.1 + Vector((0, seed, 0))); v.co = Vector((n.x * r * k, n.y * r * k, n.z * r * k * squash)) + Vector(c)
    return o


def save(objs, name):
    m = bpy.data.materials.new('far_leaves')
    for o in objs: o.data.materials.clear(); o.data.materials.append(m)
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); o = bpy.context.object; o.name = name
    for p in o.data.polygons: p.use_smooth = True
    bpy.ops.export_scene.fbx(filepath=str(OUT / f'{name}.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', apply_unit_scale=True, global_scale=1., mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP')
    print('CHUCK_WDKIT', name, len(o.data.polygons), [round(x) for x in o.dimensions])


wipe(); random.seed(5)
parts = [blob((0, 0, 62), 34, 1, sub=2)] + [blob((math.cos(a) * 26, math.sin(a) * 26, 46 + random.uniform(-8, 10)), random.uniform(20, 27), a) for a in (0.2, 1.5, 2.8, 4.0, 5.3)]
bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=4, depth=40, location=(0, 0, 18)); parts.append(bpy.context.object); save(parts, 'SM_WdFarOak')
wipe(); parts = []
for i in range(5):
    bpy.ops.mesh.primitive_cone_add(vertices=9, radius1=27 - i * 5, radius2=1.5, depth=34, location=(0, 0, 26 + i * 16)); o = bpy.context.object
    for v in o.data.vertices: v.co.x *= 1 + .22 * noise.noise(v.co * .11 + Vector((i, 0, 0))); v.co.y *= 1 + .22 * noise.noise(v.co * .13 + Vector((0, i, 0)))
    parts.append(o)
save(parts, 'SM_WdFarFir')
