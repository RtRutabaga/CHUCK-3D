"""Import the sewer's radioactive alligator (Tools/build_city_alligator.py) into /Game/Characters/Alligator.

UnrealEditor-Cmd <uproject> -ExecutePythonScript=Tools/import_city_alligator.py -unattended -nosplash -NoLiveCoding

As the raccoon (Tools/import_city_raccoon.py): a skinned mesh with its own skeleton and no clips (ACityAlligator poses the
bones), one material per region slot (M_Gator<Slot>); the eyes and the flanks' patches glow green (the radiation).
Existing materials are rebuilt.
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'SourceAssets/Enemies/Alligator'
DEST = '/Game/Characters/Alligator'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary


def node(mat, cls, **props):
    n = LIB.create_material_expression(mat, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


# Per-region materials (the mesh's slots): (colour, roughness, specular, glow). Linear colours; a wet hide.
REGIONS = {
    'Hide': ((.03, .04, .024), .45, .45, 0.),
    'Scute': ((.016, .022, .013), .55, .4, 0.),
    'Belly': ((.2, .18, .11), .5, .4, 0.),
    'Eye': ((.25, 1., .15), .1, .7, 6.),
    'Tooth': ((.55, .5, .38), .35, .5, 0.),
    'Mouth': ((.28, .1, .08), .3, .5, 0.),
    'Glow': ((.12, .5, .08), .4, .45, .9),
}


def region_material(name, colour, rough, spec, glow):
    mat = unreal.load_asset(DEST + '/M_Gator' + name)
    if mat:
        LIB.delete_all_material_expressions(mat)
    else:
        mat = TOOLS.create_asset('M_Gator' + name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    try:
        LIB.connect_material_property(node(mat, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(*colour, 1)), '', unreal.MaterialProperty.MP_BASE_COLOR)
        LIB.connect_material_property(node(mat, unreal.MaterialExpressionConstant, r=rough), '', unreal.MaterialProperty.MP_ROUGHNESS)
        LIB.connect_material_property(node(mat, unreal.MaterialExpressionConstant, r=spec), '', unreal.MaterialProperty.MP_SPECULAR)
        if glow > 0:
            LIB.connect_material_property(node(mat, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(colour[0] * glow, colour[1] * glow, colour[2] * glow, 1)), '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mat.set_editor_property('used_with_skeletal_mesh', True)
    except Exception:
        ASSETS.delete_loaded_asset(mat)
        raise
    LIB.recompile_material(mat)
    ASSETS.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat

options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = True
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
options.automated_import_should_detect_type = False
options.import_materials = options.import_textures = options.import_animations = False
options.create_physics_asset = False
options.skeletal_mesh_import_data.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
options.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose', True)
materials = {name: region_material(name, *spec) for name, spec in REGIONS.items()}
task = unreal.AssetImportTask()
task.filename = str(SOURCE / 'SK_Alligator.fbx'); task.destination_path = DEST; task.destination_name = 'SK_Alligator'
task.automated = True; task.replace_existing = True; task.save = True; task.options = options
TOOLS.import_asset_tasks([task])
mesh = unreal.load_asset(f'{DEST}/SK_Alligator')
if not isinstance(mesh, unreal.SkeletalMesh):
    raise RuntimeError('Alligator mesh is not skeletal')
mats = mesh.get_editor_property('materials')
for index, m in enumerate(mats):
    slot = str(m.get_editor_property('material_slot_name')).split('.')[0]
    if slot not in materials:
        raise RuntimeError(f'Unexpected alligator slot {slot}')
    m.material_interface = materials[slot]
    mats[index] = m          # the list holds copies: write each slot back
mesh.set_editor_property('materials', mats)
ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
mats = mesh.get_editor_property('materials')
if any(m.material_interface != materials[str(m.material_slot_name).split('.')[0]] for m in mats):
    raise RuntimeError('Alligator material assignments did not persist')
skeleton = mesh.get_editor_property('skeleton')
ASSETS.save_loaded_asset(skeleton, only_if_is_dirty=False)
box = mesh.get_bounds().box_extent
print(f'CHUCK_ALLIGATOR_IMPORTED slots={[str(m.get_editor_property("material_slot_name")) for m in mats]} extent=({box.x:.1f},{box.y:.1f},{box.z:.1f})')
