"""Blender 4.5.14: do the wizard's legs come out through his robe? (Claude, 2027-01-02; user: "The wizard's shoe has an invisible leg".)

blender --background --python Tools/check_hero_robe.py [-- --every N] [--review DIR] [--root DIR]
  -> CHUCK_ROBE_CLIP <clip> frames=<n> out_frames=<frames where one comes through> worst=<faces of the leg that cross the robe> @<frame>
     CHUCK_ROBE_CHECK failures=<clips with more than a graze> shafts=<1: there is leg inside the robe up to the knee>

Each clip is solved as build_hero_anims.py solves it. The legs: skin, boots and breeches whose points are held by a leg's bones.
A few faces touching (GRAZE) is cloth lying on a leg.
"""
import importlib.util, sys
from pathlib import Path
import bpy
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('hero_anims', ROOT / 'Tools/build_hero_anims.py')
ha = importlib.util.module_from_spec(spec); spec.loader.exec_module(ha)
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
def arg(n, d=None): return argv[argv.index(n) + 1] if n in argv else d
EVERY, REVIEW = int(arg('--every', 4)), arg('--review')
if arg('--root'): ha.HEROES = Path(arg('--root'))

GRAZE = 12
rig = ha.Rig('Wizard'); bpy.context.scene.render.fps = ha.FPS; who = ha.Wizard(rig)
meshes = [c for c in rig.obj.children if c.type == 'MESH' and c.vertex_groups]
robe = [m for m in meshes if any(s.material and s.material.name.startswith('Skirt') for s in m.material_slots)]
def legs(m):
    names = {g.index: g.name for g in m.vertex_groups}; out = []
    for v in m.data.vertices:
        if v.groups and (m.matrix_world @ v.co).z < rig.rest_h['thigh_l'].z - .2:   # (above it, the breeches lie against the robe's body, unseen)
            g = max(v.groups, key=lambda g: g.weight)
            if names.get(g.group, '').startswith(('calf', 'foot', 'thigh')): out.append(v.index)
    return out
leg = {m.name: legs(m) for m in meshes if m not in robe and any(s.material and s.material.name.split('.')[0] in ('Skin', 'Boots', 'Robe', 'Trousers') for s in m.material_slots)}
knee = rig.rest_h['calf_l'].z
shafts = sum(1 for m in meshes if m.name in leg for i in leg[m.name] if knee - .12 < (m.matrix_world @ m.data.vertices[i].co).z < knee - .02)
fails = 0
for clip, make in ha.WIZARD_CLIPS.items():
    poses, _ = make(who); ha.key(rig, poses, f'robe_{clip}'); worst, at, n = 0, 1, 0
    for f in range(1, len(poses) + 1, EVERY):
        bpy.context.scene.frame_set(f); dg = bpy.context.evaluated_depsgraph_get(); V, P = [], []
        for m in robe:
            e = m.evaluated_get(dg); me = e.to_mesh(); b = len(V); V += [m.matrix_world @ v.co for v in me.vertices]; P += [tuple(b + i for i in p.vertices) for p in me.polygons]; e.to_mesh_clear()
        tree = BVHTree.FromPolygons(V, P); cross = 0
        for m in meshes:
            if not leg.get(m.name): continue
            e = m.evaluated_get(dg); me = e.to_mesh(); mine = set(leg[m.name])
            tris = [tuple(p.vertices) for p in me.polygons if all(i in mine for i in p.vertices)]
            cross += len({i for i, _ in BVHTree.FromPolygons([m.matrix_world @ v.co for v in me.vertices], tris).overlap(tree)}) if tris else 0
            e.to_mesh_clear()
        n += cross > GRAZE
        if cross > worst: worst, at = cross, f
    fails += worst > GRAZE
    print(f'CHUCK_ROBE_CLIP {clip} frames={len(poses)} out_frames={n} worst={worst}@{at}', flush=True)
    if REVIEW:
        ha.REVIEW = REVIEW; fr = sorted({1, at, max(1, len(poses) // 2)})
        ha.review_keys(rig, f'robe_{clip}', fr, view=((3., -2.2, .7), (88, 0, 54)), size=(420, 520), scale=1.7)
        ha.review_keys(rig, f'robe_{clip}', fr, tag='back', view=((-3., 1.6, .5), (92, 0, 242)), size=(420, 520), scale=1.7)
    rig.obj.animation_data.action = None
print(f'CHUCK_ROBE_CHECK failures={fails} shafts={int(shafts > 20)}')
