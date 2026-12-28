"""Blender 4.5 LTS: author only the named clips onto the saved Chuck_V1.blend (2026-12-27).

blender --background SourceAssets/Chuck/V1/Chuck_V1.blend --python Tools/author_chuck_clips.py -- SmokeIn,SmokeLoop [--draft [--frames 0,30,60]]

The clips themselves live in Tools/build_chuck_v1.py; this runs that file's clip section against the saved rig, so one clip
can be added or changed without rebuilding the mesh, its textures' UVs or any other clip. It writes those clips' FBX files,
their manifest entries, ChuckClipData.h and the .blend. --draft writes nothing but Local/smoke/draft.blend, for review;
--frames poses only those frames, which takes seconds.
"""
import json
import math
import runpy
import sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
from chuck_v1_pose import Poser  # noqa: E402
import chuck_v1_shape as SHAPE  # noqa: E402

args = sys.argv[sys.argv.index('--') + 1:]
wanted = args[0].split(',')
draft = '--draft' in args
source = (ROOT / 'Tools/build_chuck_v1.py').read_text(encoding='utf-8')
clip_part = source.split('# ---------------------------------------------------------------- clips\n', 1)[1]
clip_part, export_part = clip_part.split('# ---------------------------------------------------------------- export\n', 1)
fbx_part = export_part.split('poser.reset()', 1)[0]
TABLE = SHAPE.load_effective_table(ROOT)
scene = bpy.context.scene


def smoothstep(x, a, b):
    t = max(0., min(1., (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# (smoothstep is Tools/build_chuck_model.py's, which build_chuck_v1.py uses)
rig = bpy.data.objects['SK_Chuck_Rig']
rig.hide_set(False)
env = {'__name__': 'chuck_clips', 'json': json, 'math': math, 'bpy': bpy, 'Vector': Vector, 'Matrix': Matrix, 'Poser': Poser, 'SHAPE': SHAPE,
       'Z': SHAPE.Z, 'TABLE': TABLE, 'rig': rig, 'body': bpy.data.objects['SK_Chuck'], 'scene': scene, 'FPS': 30, 'ROOT': ROOT,
       'smoothstep': smoothstep, 'H': lambda n: Vector(TABLE[n]['head']), 'T': lambda n: Vector(TABLE[n]['tail']),
       'TAIL': [f'tail_{i}' for i in range(6)]}
env['TAIL_RADIUS'] = {b: (1.78 - 1.5 * i / 6, 1.78 - 1.5 * (i + 1) / 6) for i, b in enumerate(env['TAIL'])}
# Only the named clips are posed; the rest are skipped at author().
gate = '    action = bpy.data.actions.new(f\'AS_Chuck_{name}\')\n'
assert clip_part.count(gate) == 1
clip_part = clip_part.replace(gate, '    if name not in WANTED: return\n    old = bpy.data.actions.get(f\'AS_Chuck_{name}\')\n    if old: bpy.data.actions.remove(old)\n' + gate)
env['WANTED'] = wanted
env['ONLY_FRAMES'] = [int(x) for x in args[args.index('--frames') + 1].split(',')] if draft and '--frames' in args else None
loop = '    for f in range(frames):\n'
assert clip_part.count(loop) == 1
clip_part = clip_part.replace(loop, loop + '        if ONLY_FRAMES and f not in ONLY_FRAMES: continue\n')
exec(compile(clip_part, 'build_chuck_v1.py:clips', 'exec'), env)
exec(compile(fbx_part, 'build_chuck_v1.py:fbx', 'exec'), env)
clips = env['CLIPS']
missing = set(wanted) - {e['name'] for _, e in clips}
assert not missing, f'no such clip: {missing}'
for action, entry in clips: action.use_fake_user = True
if draft:
    out = ROOT / 'Local/smoke'; out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / 'draft.blend'), copy=True)
else:
    v1 = ROOT / 'SourceAssets/Chuck/V1'
    path = v1 / 'Animations/manifest.json'
    manifest = json.loads(path.read_text(encoding='utf-8'))
    for action, entry in clips:
        rig.animation_data.action = action
        scene.frame_start, scene.frame_end = entry['first_frame'], entry['last_frame']
        bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True)
        bpy.context.view_layer.objects.active = rig
        bpy.ops.export_scene.fbx(filepath=str(v1 / entry['file']), use_selection=True, object_types={'ARMATURE'},
                                 bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
                                 bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
                                 bake_anim_simplify_factor=0., bake_anim_step=1., **env['FBX'])
        at = next((i for i, c in enumerate(manifest['clips']) if c['name'] == entry['name']), None)
        if at is None: manifest['clips'].append(entry)
        else: manifest['clips'][at] = entry
    path.write_text(json.dumps(manifest, indent=1) + '\n', encoding='utf-8')
    runpy.run_path(str(ROOT / 'Tools/gen_chuck_clip_data.py'), run_name='__main__')
    rig.animation_data.action = None
    scene.frame_start, scene.frame_end = 0, 59
    env['poser'].reset()
    bpy.ops.wm.save_as_mainfile(filepath=str(v1 / 'Chuck_V1.blend'))
print('CHUCK_CLIPS_AUTHORED', [(e['name'], e['frame_count'], e['max_leg_reach_ratio']) for _, e in clips], 'draft' if draft else 'saved')
