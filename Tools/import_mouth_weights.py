"""Bring the mended lips (Tools/fix_mouth_weights.py) into Unreal: each SK_<Name>.fbx again over its mesh, and nothing else.

UnrealEditor-Cmd <uproject> -ExecutePythonScript=Tools/import_mouth_weights.py -unattended -nosplash -NoLiveCoding
CHUCK_MOUTHS_ONLY=Name,Name limits it; CHUCK_MOUTHS_RESHAPED=1 allows a changed shape. Materials, detail levels, bounds, physics and skeleton stay as they were (checked).
"""
from pathlib import Path
import os
import unreal

ROOT = Path(__file__).resolve().parents[1]
ONLY = {x.strip() for x in os.environ.get('CHUCK_MOUTHS_ONLY', '').split(',') if x.strip()}
SETS = (('NPCs/Humans', '/Game/Characters/Humans', False), ('NPCs/Fey', '/Game/Characters/FeyTrio', True), ('Heroes', '/Game/Characters/Heroes', True))
RESHAPED = bool(os.environ.get('CHUCK_MOUTHS_RESHAPED'))
TOOLS, ASSETS = unreal.AssetToolsHelpers.get_asset_tools(), unreal.EditorAssetLibrary
SUB = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
KEEP = ('positive_bounds_extension', 'negative_bounds_extension', 'physics_asset', 'shadow_physics_asset', 'post_process_anim_blueprint')


def state(mesh):
    b = mesh.get_bounds().box_extent
    return {'mats': [(str(m.material_slot_name), m.material_interface.get_path_name() if m.material_interface else '') for m in mesh.get_editor_property('materials')],
            'lods': [SUB.get_num_verts(mesh, i) for i in range(SUB.get_lod_count(mesh))], 'box': tuple(round(x, 1) for x in (b.x, b.y, b.z)),
            'skel': mesh.get_editor_property('skeleton').get_path_name(), 'keep': {k: str(mesh.get_editor_property(k)) for k in KEEP}}


failed, done = [], 0
for source, dest, ref_pose in SETS:
    for fbx in sorted((ROOT / 'SourceAssets' / source).glob('*/SK_*.fbx')):
        name = fbx.stem[3:]; folder = f'{dest}/{name.removeprefix("Hero") if source == "Heroes" else name}'; path = f'{folder}/{fbx.stem}'
        if (ONLY and name not in ONLY) or b'lid_upper_l' not in fbx.read_bytes(): continue
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.SkeletalMesh): unreal.log_warning(f'CHUCK_MOUTH_IMPORT_ABSENT {name}'); continue
        was = state(mesh); mats = {str(m.material_slot_name): m.material_interface for m in mesh.get_editor_property('materials')}; kept = {k: mesh.get_editor_property(k) for k in KEEP}
        o = unreal.FbxImportUI()
        o.import_mesh = True; o.import_as_skeletal = True; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH; o.automated_import_should_detect_type = False
        o.import_materials = o.import_textures = o.import_animations = False; o.create_physics_asset = False; o.skeleton = mesh.get_editor_property('skeleton')
        d = o.skeletal_mesh_import_data
        d.set_editor_property('update_skeleton_reference_pose', ref_pose)
        d.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        d.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
        t = unreal.AssetImportTask(); t.filename = str(fbx); t.destination_path = folder; t.destination_name = fbx.stem
        t.automated = True; t.replace_existing = True; t.save = False; t.options = o
        TOOLS.import_asset_tasks([t])
        mesh = unreal.load_asset(path)
        slots = mesh.get_editor_property('materials')
        for i, m in enumerate(slots):
            if str(m.material_slot_name) in mats: m.material_interface = mats[str(m.material_slot_name)]; slots[i] = m
        mesh.set_editor_property('materials', slots)
        for k, v in kept.items(): mesh.set_editor_property(k, v)
        if SUB.get_lod_count(mesh) != len(was['lods']) and len(was['lods']) > 1:
            SUB.regenerate_lod(mesh, len(was['lods']), True, False); unreal.ChuckReviewLibrary.fix_lod_materials(mesh, True)
        now = state(mesh); off = [k for k in was if k != 'lods' and was[k] != now[k]]
        if 'mats' in off and set(now['mats']) < set(was['mats']): off.remove('mats')   # (an old slot no triangle used, gone)
        if len(was['lods']) != len(now['lods']) or abs(was['lods'][0] - now['lods'][0]) > .01 * was['lods'][0]: off.append('lods')
        unreal.log(f'CHUCK_MOUTH_IMPORTED {name} lods={was["lods"]}->{now["lods"]} changed={off}')
        if RESHAPED: off = [k for k in off if k not in ('lods', 'box')]   # (a mesh changed on purpose, its slots and skeleton the same: the wizard's legs, 2027-01-02)
        if off: failed.append(name); unreal.log_warning(f'CHUCK_MOUTH_IMPORT_DIFFERS {name} ' + ' | '.join(f'{k}: {was[k]} -> {now[k]}' for k in off)); continue   # (not saved)
        ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False); done += 1
unreal.log(f'CHUCK_MOUTH_IMPORT_READY {done} failed={failed}')
