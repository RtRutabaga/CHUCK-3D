"""Import the Collided Desert's orc (Tools/build_desert_creatures.py) into /Game/Art/Desert/Creatures (Claude, 2026-12-16;
docs/regions/COLLIDED-DESERT.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  Material: the Phlegethos creatures' master (/Game/Art/Phlegethos/Creatures/M_PhlegCreature, only loaded here): vertex colour
  RGB the albedo, A the glow, a tiling detail normal.
  SK_Orc   a skeletal mesh on the temple skeleton's own skeleton (/Game/Characters/Skeleton), so its clips play on it.
Only these assets and their instance are created or replaced.
"""
from pathlib import Path
import json
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'SourceAssets/Enemies/Desert'
DEST = '/Game/Art/Desert/Creatures'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
LIB = unreal.MaterialEditingLibrary
UV = json.loads((SOURCE / 'creatures.json').read_text())
ASSETS.make_directory(DEST)
MASTER = unreal.load_asset('/Game/Art/Phlegethos/Creatures/M_PhlegCreature')
if not MASTER: raise RuntimeError('M_PhlegCreature missing: run Tools/import_phleg_creatures.py first')

def instance(name, mesh_key, detail, detail_cm, params):
    mi = unreal.load_asset(f'{DEST}/{name}') or TOOLS.create_asset(name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property('parent', MASTER)
    LIB.set_material_instance_texture_parameter_value(mi, 'Detail', unreal.load_asset(detail))
    LIB.set_material_instance_scalar_parameter_value(mi, 'Tiling', UV[mesh_key]['uv_cm'] / detail_cm)
    for k, v in params.items():
        if isinstance(v, tuple): LIB.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1))
        else: LIB.set_material_instance_scalar_parameter_value(mi, k, v)
    LIB.update_material_instance(mi)
    ASSETS.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


BONE_N = '/Game/Characters/Skeleton/T_SkeletonBone_N'
MI = {'SK_Orc': instance('MI_Orc', 'SK_Orc', BONE_N, 5., {'Gamma': 2.2, 'Roughness': .58, 'DetailStrength': .3, 'GlowColor': (1., .6, .2), 'GlowStrength': 6.})}


def set_slots(mesh, mat):
    key = 'materials' if isinstance(mesh, unreal.SkeletalMesh) else 'static_materials'
    mats = mesh.get_editor_property(key)
    for i, m in enumerate(mats):
        m.material_interface = mat; mats[i] = m
    mesh.set_editor_property(key, mats)


skeleton = unreal.load_asset('/Game/Characters/Skeleton/SK_TempleSkeleton').get_editor_property('skeleton')
o = unreal.FbxImportUI()
o.import_mesh = True; o.import_as_skeletal = True
o.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
o.automated_import_should_detect_type = False
o.import_materials = o.import_textures = o.import_animations = False
o.create_physics_asset = False
o.skeleton = skeleton
o.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose', False)
o.skeletal_mesh_import_data.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
o.skeletal_mesh_import_data.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
t = unreal.AssetImportTask()
t.filename = str(SOURCE / 'SK_Orc.fbx'); t.destination_path = DEST; t.destination_name = 'SK_Orc'
t.automated = True; t.replace_existing = True; t.save = False; t.options = o
TOOLS.import_asset_tasks([t])
mesh = unreal.load_asset(f'{DEST}/SK_Orc')
if not isinstance(mesh, unreal.SkeletalMesh) or mesh.get_editor_property('skeleton') != skeleton:
    raise RuntimeError('SK_Orc: not a skeletal mesh on the temple skeleton')
set_slots(mesh, MI['SK_Orc'])
lod_ok = False
try:
    lod_ok = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 3, True, False)
except Exception as e:
    unreal.log_warning(f'CHUCK_DESERT_CREATURE_LOD_FAILED SK_Orc {e}')
ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
box = mesh.get_bounds().box_extent
unreal.log(f'CHUCK_DESERT_CREATURE_IMPORTED SK_Orc extent=({box.x:.0f},{box.y:.0f},{box.z:.0f}) lod_ok={lod_ok}')

