"""Blender 4.5.14: Waterdeep's prop kit from the CC0 Poly Haven models (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md).

blender --background --factory-startup --python Tools/build_waterdeep_kit.py
  SourceAssets/Props/Waterdeep/Models (Tools/Fetch-Waterdeep.ps1) -> SourceAssets/Props/Waterdeep/Kit/SM_Wd*.fbx (cm, origin on the ground)
The scans are reduced to what a crowd of them can carry; the three ships keep all their detail. Tools/create_waterdeep_assets.py makes their materials, Tools/import_waterdeep_kit.py brings them in.
"""
from pathlib import Path
import math, os, random, sys
import bpy
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parents[1]; SRC = ROOT / 'SourceAssets/Props/Waterdeep/Models'; OUT = ROOT / 'SourceAssets/Props/Waterdeep/Kit'; OUT.mkdir(exist_ok=True)
scene = bpy.context.scene; scene.unit_settings.system = 'METRIC'; scene.unit_settings.scale_length = .01


ONLY = [x for x in os.environ.get('CHUCK_WD_ONLY', '').split(',') if x]


def wipe(): bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)


def load(asset):
    before = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=str(SRC / asset / f'{asset}.gltf'))
    new = [o for o in bpy.data.objects if o not in before]; out = []
    for o in new:
        if o.type != 'MESH': continue
        me = o.data.copy(); me.transform(o.matrix_world); q = bpy.data.objects.new(o.name + '_kit', me); bpy.context.collection.objects.link(q); out.append(q)
    for o in new: bpy.data.objects.remove(o, do_unlink=True)
    return out


def box(objs): p = [v.co for o in objs for v in o.data.vertices]; return Vector(map(min, zip(*p))), Vector(map(max, zip(*p)))
def move(objs, m):
    for o in objs: o.data.transform(m)
def ground(objs): lo, hi = box(objs); move(objs, Matrix.Translation((-(lo.x + hi.x) / 2, -(lo.y + hi.y) / 2, -lo.z)))
def tris(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)


def reduce(o, want):
    n = tris(o)
    if n > want:
        d = o.modifiers.new('D', 'DECIMATE'); d.ratio = want / n; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier='D')


def copy(o): q = bpy.data.objects.new(o.name, o.data.copy()); bpy.context.collection.objects.link(q); return q


def save(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1: bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active; o.name = name; o.data.name = name
    while len(o.data.uv_layers) > 1: o.data.uv_layers.remove(o.data.uv_layers[-1])
    if ONLY and name not in ONLY: return
    bpy.ops.export_scene.fbx(filepath=str(OUT / f'{name}.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', apply_unit_scale=True, global_scale=1., mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP')
    lo, hi = box([o]); print('CHUCK_WDKIT', name, 'tris', tris(o), 'size', [round(x) for x in hi - lo], 'min', [round(x) for x in lo], 'mats', [m.name for m in o.data.materials])
    bpy.data.objects.remove(o, do_unlink=True)


# --- ships: along +X (their bows), the keel's bottom at 0
def ropes(o, wide=8.):
    # Her ropes are flat ribbons 2.5 cm wide: from the shore they were lost, and their blocks hung in the air. Each is made
    # `wide` across, and given a second ribbon square to the first.
    import bmesh, numpy as np
    bm = bmesh.new(); bm.from_mesh(o.data); rig = {i for i, m in enumerate(o.data.materials) if 'rigging' in m.name}; seen = set(); n = 0; twins = []
    bm.verts.ensure_lookup_table()
    for v0 in bm.verts:
        if v0 in seen or not v0.link_faces or v0.link_faces[0].material_index not in rig: continue
        part = []; todo = [v0]; seen.add(v0)
        while todo:
            v = todo.pop(); part.append(v)
            for e in v.link_edges:
                w = e.other_vert(v)
                if w not in seen: seen.add(w); todo.append(w)
        c = np.array([v.co for v in part]); c -= c.mean(0); s = 2 * np.sqrt(np.maximum(0, np.linalg.eigvalsh(c.T @ c / len(c))))
        if s[2] < 15: continue
        group = {}; rows = []   # its cross-sections: vertices joined by edges shorter than it is wide
        for v in part:
            if v in group: continue
            g = [v]; group[v] = len(rows); st = [v]
            while st:
                a = st.pop()
                for e in a.link_edges:
                    b = e.other_vert(a)
                    if b not in group and e.calc_length() < 6: group[b] = len(rows); g.append(b); st.append(b)
            rows.append(g)
        mid = [sum((v.co for v in g), Vector()) / len(g) for g in rows]; far = [max((v.co - m).length for v in g) for g, m in zip(rows, mid)]
        if len(rows) < 2 or max(far) > 4.5 or min(far) < .3: continue
        way = [Vector() for _ in rows]
        for v in part:
            for e in v.link_edges:
                a, b = group[v], group[e.other_vert(v)]
                if a != b: d = (mid[b] - mid[a]).normalized(); way[a] += d if d.dot(way[a]) >= 0 else -d
        move = {v: (v.co - mid[group[v]]) * (wide / 2 / far[group[v]]) for v in part}
        for v in part: v.co = mid[group[v]] + move[v]
        flat = all(len(g) <= 2 for g in rows); n += 1
        if flat: twins.append((list({f for v in part for f in v.link_faces}), {tuple(v.co): mid[group[v]] + way[group[v]].normalized().cross(move[v]) for v in part}))
    for faces, to in twins:
        d = bmesh.ops.duplicate(bm, geom=faces)['geom']
        for v in d:
            if isinstance(v, bmesh.types.BMVert): v.co = to[tuple(v.co)]
    bm.to_mesh(o.data); bm.free(); print(f'KIT_ROPES {o.name} thickened={n} crossed={len(twins)}')


def ship(asset):   # (the glTF importer has already brought them to the scene's centimetres)
    o = load(asset)
    if asset == 'ship_pinnace': move(o, Matrix.Rotation(math.pi / 2, 4, 'Z'))
    for x in o: ropes(x)
    ground(o); return o
# (2026-12-29) one at a time under way off the mouth (DockShips.cpp), so each keeps all its detail: cut down to a tenth, their
# hulls had holes and their masts gaps
for asset, name in (('ship_pinnace', 'SM_WdSailPinnace'), ('dutch_ship_large_01', 'SM_WdSailLarge'), ('dutch_ship_medium', 'SM_WdSailMedium')): wipe(); save(ship(asset), name)
# --- single things
for asset, name, want, height in (('gothic_statue', 'SM_WdStatue', 14000, 250), ('potted_plant_01', 'SM_WdPotTree', 9000, 0), ('potted_plant_02', 'SM_WdPotLeaf', 5000, 0), ('large_castle_door', 'SM_WdGreatDoor', 6000, 0), ('wicker_basket_01', 'SM_WdBasket', 1500, 0),
                                  ('wicker_basket_02', 'SM_WdBasketRound', 1800, 0), ('wine_barrel_01', 'SM_WdWineBarrel', 14000, 0), ('wooden_bucket_01', 'SM_WdBucket', 1500, 0), ('painted_wooden_bench', 'SM_WdBench', 700, 0), ('planter_box_02', 'SM_WdPlanter', 900, 0)):
    wipe(); o = load(asset)
    for x in o:
        if 'pebbles' in x.name: reduce(x, 900)
    n = sum(map(tris, o))
    for x in o: reduce(x, max(120, want * tris(x) / n))
    ground(o)
    if height: lo, hi = box(o); move(o, Matrix.Scale(height / hi.z, 4))
    save(o, name)
# --- window flowers: a bed 84 x 20 cm, heaped and spilling over its front (+Y), soil at 0; its blossoms are built (heads of
#     five-petalled florets, one plain colour each), its leaves the scanned plants
def material(name): return bpy.data.materials.get(name) or bpy.data.materials.new(name)


def heads(slot, places, size, florets):   # each a ball of florets
    verts, faces, uvs = [], [], []
    for (x, y, z), tip in places:
        r = size * random.uniform(.8, 1.15); base = len(verts)
        for k in range(florets):
            t = math.acos(1 - 1.35 * (k + .5) / florets); a = k * 2.399963; n = Vector((math.sin(t) * math.cos(a), math.sin(t) * math.sin(a), math.cos(t))); n = (n + Vector((0, tip, 0))).normalized()
            c = Vector((x, y, z)) + n * r; u = n.orthogonal().normalized(); w = n.cross(u); f = r * random.uniform(.5, .66); ph = random.uniform(0, 6.28); i0 = len(verts); verts.append(c - n * f * .18)
            for p in range(5):
                for off, rad, up in ((-.52, .62, .10), (0., 1., .16), (.52, .62, .10)):
                    q = ph + p * 1.2566 + off * .95; verts.append(c + (u * math.cos(q) + w * math.sin(q)) * f * rad + n * f * up)
                j = i0 + 1 + p * 3; faces += [(i0, j, j + 1), (i0, j + 1, j + 2)]
    me = bpy.data.meshes.new(slot); me.from_pydata(verts, [], faces); me.uv_layers.new(name='UVMap'); me.materials.append(material(slot)); o = bpy.data.objects.new(slot, me); bpy.context.collection.objects.link(o); return o


def bed(seed, asset, names, name, size, per, count, blooms):
    wipe(); random.seed(seed); src = [x for x in load(asset) if any(x.name.startswith(n + '_') for n in names)]; assert len(src) == len(names), [x.name for x in bpy.data.objects]
    for x in src: ground([x]); lo, hi = box([x]); move([x], Matrix.Scale(size / max(hi.z, .7 * (hi.x - lo.x)), 4)); reduce(x, per)
    out = []
    for i in range(count):
        q = copy(src[i % len(src)]); f = (i + .5) / count - .5; y = random.uniform(-6, 7)
        q.data.transform(Matrix.Translation((f * 80 + random.uniform(-3, 3), y, -3)) @ Matrix.Rotation(-math.radians(6 + 6 * max(0, y)), 4, 'X') @ Matrix.Rotation(random.uniform(0, 6.28), 4, 'Z') @ Matrix.Scale(random.uniform(.8, 1.2), 4)); out.append(q)
    for slot, n, r, fl in blooms:
        at = []
        for i in range(n): f = (i + .5) / n - .5; y = random.uniform(-7, 15); at.append((((f * 82 + random.uniform(-4, 4)), y, random.uniform(9, 19) - max(0, y - 5) * 1.35), .9 if y > 7 else .3))
        out.append(heads(slot, at, r, fl))
    save(out, name)


bed(3, 'periwinkle_plant', ('periwinkle_plant_04', 'periwinkle_plant_06', 'periwinkle_plant_05'), 'SM_WdFlowersA', 24, 230, 15, (('blossom_red', 15, 4.4, 11), ('blossom_pink', 9, 3.8, 11)))
bed(7, 'flower_gazania', ('flower_gazania_c', 'flower_gazania_d', 'flower_gazania_e'), 'SM_WdFlowersB', 23, 260, 14, (('blossom_white', 16, 3.6, 11), ('blossom_yellow', 8, 3.2, 10)))
bed(11, 'periwinkle_plant', ('periwinkle_plant_04', 'periwinkle_plant_03', 'periwinkle_plant_05'), 'SM_WdFlowersC', 25, 230, 15, (('blossom_violet', 17, 3.9, 11), ('blossom_white', 8, 3.3, 10)))
# --- a street tree from the jacaranda: its wood reduced, one leaf spray in several kept and made larger to fill its place
wipe(); import bmesh; o = load('jacaranda_tree'); assert len(o) == 1; t = o[0]; ground([t]); lo, hi = box([t]); print('CHUCK_WDKIT tree', [round(x) for x in hi - lo], [m.name for m in t.data.materials])
bpy.context.view_layer.objects.active = t; t.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.separate(type='MATERIAL'); bpy.ops.object.mode_set(mode='OBJECT')
parts = [x for x in bpy.context.scene.objects if x.type == 'MESH']; wood = []; leaf = None
for x in parts:
    used = x.data.materials[x.data.polygons[0].material_index].name if x.data.polygons else ''
    print('CHUCK_WDKIT part', used, tris(x))
    if 'leaves' in used: leaf = x
    else: reduce(x, 9000 if 'trunk' in used else 12000); wood.append(x)
import numpy as np
me = leaf.data; nv = len(me.vertices); co = np.empty(nv * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
ed = np.empty(len(me.edges) * 2, np.int32); me.edges.foreach_get('vertices', ed); ed = ed.reshape(-1, 2); lab = np.arange(nv)
while True:   # islands: the least vertex number spread along the edges
    m = np.minimum(lab[ed[:, 0]], lab[ed[:, 1]]); new = lab.copy(); np.minimum.at(new, ed[:, 0], m); np.minimum.at(new, ed[:, 1], m); new = new[new]
    if (new == lab).all(): break
    lab = new
ids, inv, cnt = np.unique(lab, return_inverse=True, return_counts=True); npoly = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', npoly); ltv = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', ltv)
fisl = inv[ltv[npoly]]; per = np.bincount(fisl, minlength=len(ids)); want = 52000; keep_p = min(1., want / max(1, len(me.polygons) * 2)); rng = np.random.default_rng(5); keep = rng.random(len(ids)) < keep_p
grow = min(3.2, keep_p ** -.5 * .82); cen = np.stack([np.bincount(inv, co[:, k]) for k in range(3)], 1) / cnt[:, None]; co = cen[inv] + (co - cen[inv]) * grow; me.vertices.foreach_set('co', co.astype(np.float32).ravel()); me.update()
print('CHUCK_WDKIT leaves islands', len(ids), 'faces each', per.mean(), 'kept', keep_p, 'grown', grow)
bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[f for f in bm.faces if not keep[fisl[f.index]]], context='FACES'); bm.to_mesh(me); bm.free()
T = [leaf] + wood; ground(T); lo, hi = box(T); move(T, Matrix.Scale(560. / hi.z, 4)); save(T, 'SM_WdTree')
# --- the pictures, at the size each needs (the ships' colour 2K, the rest 1K) -> Kit/Tex
(OUT / 'Tex').mkdir(exist_ok=True)
DONE = {p.name for p in (OUT / 'Tex').glob('*.jpg')}
for f in sorted(SRC.glob('*/textures/*_2k.jpg')):
    asset = f.parents[1].name
    if asset == 'flower_heliophila': continue
    if f.name.replace('_2k', '') in DONE: continue
    px = 2048 if asset == 'dutch_ship_medium' or ('ship' in asset and '_diff_' in f.name) else 1024
    img = bpy.data.images.load(str(f)); img.scale(px, px); img.filepath_raw = str(OUT / 'Tex' / f.name.replace('_2k', '')); img.file_format = 'JPEG'; img.save(quality=92); bpy.data.images.remove(img)
print('CHUCK_WDKIT textures', len(list((OUT / 'Tex').glob('*.jpg'))))
