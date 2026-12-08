"""Import Zephyros' griffons (Tools/build_fey_griffon.py) into /Game/Art/Feywild/Creatures/Griffon (Claude, 2026-12-06;
docs/regions/ZEPHYROS-TOWER.md slice 2).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  SK_FeyGriffon  a skeletal mesh on a skeleton of its own (SKEL_FeyGriffon); posed in code (FeyGriffon.cpp, a poseable
                 mesh). Its material is the great hare's M_FeyHareFur (Tools/import_fey_hare.py: the CC0 fur projected in
                 the rest space over the vertex colours, the sleek mask in vertex alpha; the game gives it a neutral Tint).
Only these assets are created or replaced.
"""
from pathlib import Path
import json
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'SourceAssets/Enemies/Feywild/Griffon'
DEST = '/Game/Art/Feywild/Creatures/Griffon'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
ASSETS.make_directory(DEST)
mat = unreal.load_asset('/Game/Art/Feywild/Creatures/Hare/M_FeyHareFur')
if not mat: raise RuntimeError('M_FeyHareFur missing: run Tools/import_fey_hare.py first')
o = unreal.FbxImportUI()
o.import_mesh = True; o.import_as_skeletal = True
o.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
o.automated_import_should_detect_type = False
o.import_materials = o.import_textures = o.import_animations = False
o.create_physics_asset = False
skel_path = f'{DEST}/SKEL_FeyGriffon'
existing = unreal.load_asset(skel_path)
if existing: o.skeleton = existing
d = o.skeletal_mesh_import_data
d.set_editor_property('update_skeleton_reference_pose', True)
d.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
d.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
t = unreal.AssetImportTask()
t.filename = str(SOURCE / 'SK_FeyGriffon.fbx'); t.destination_path = DEST; t.destination_name = 'SK_FeyGriffon'
t.automated = True; t.replace_existing = True; t.save = False; t.options = o
TOOLS.import_asset_tasks([t])
mesh = unreal.load_asset(f'{DEST}/SK_FeyGriffon')
if not isinstance(mesh, unreal.SkeletalMesh): raise RuntimeError('SK_FeyGriffon: not a skeletal mesh')
if not existing:
    made = mesh.get_editor_property('skeleton')
    if not ASSETS.rename_asset(made.get_path_name().split('.')[0], skel_path): raise RuntimeError('SK_FeyGriffon: skeleton rename')
    mesh = unreal.load_asset(f'{DEST}/SK_FeyGriffon')
mats = mesh.get_editor_property('materials')
for i, m in enumerate(mats):
    m.material_interface = mat; mats[i] = m
mesh.set_editor_property('materials', mats)
# Raised wings and flight take it beyond its rest bounds.
mesh.set_editor_property('positive_bounds_extension', unreal.Vector(150, 60, 300))
mesh.set_editor_property('negative_bounds_extension', unreal.Vector(150, 60, 120))
lod_ok = False
try:
    lod_ok = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 3, True, False)
except Exception as e:
    unreal.log_warning(f'CHUCK_FEY_GRIFFON_LOD_FAILED {e}')
ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
ASSETS.save_loaded_asset(mesh.get_editor_property('skeleton'), only_if_is_dirty=False)
box = mesh.get_bounds().box_extent
unreal.log(f'CHUCK_FEY_GRIFFON_IMPORTED extent=({box.x:.0f},{box.y:.0f},{box.z:.0f}) lod_ok={lod_ok}')
unreal.log('CHUCK_FEY_GRIFFON_READY')
