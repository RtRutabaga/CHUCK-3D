"""Import the blue dragon (Tools/build_blue_dragon.py) into /Game/Characters/BlueDragon (Claude, 2026-12-24).

Tools/Import-BlueDragon.ps1, or:
UnrealEditor-Cmd <uproject> -ExecutePythonScript=Tools/import_blue_dragon.py -unattended -nosplash -NoLiveCoding

SK_BlueDragon with its own skeleton and no clips (ADesertDragon poses it), LODs, the baked textures and four materials:
- M_BlueDragonSkin: the baked colour, normal (green flipped: Blender bakes OpenGL normals) and occlusion/roughness.
- M_BlueDragonHorn: horns, claws, teeth, spines, the wings' fingers: the vertex colour, satin.
- M_BlueDragonMembrane: wings and frills: the vertex colour, thin enough for the low sun to shine through.
- M_BlueDragonEye: the vertex colour, wet, its iris faintly lit.
Materials are rebuilt on every run (they are generated, not hand-edited).
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'SourceAssets/Enemies/BlueDragon'
DEST = '/Game/Characters/BlueDragon'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty


def node(mat, cls, x=0, y=0, **props):
    n = LIB.create_material_expression(mat, cls, x, y)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin_b, pin_a=''):
    if not LIB.connect_material_expressions(a, pin_a, b, pin_b): raise RuntimeError(f'link {pin_a}->{pin_b}')


def out(e, prop, pin=''):
    if not LIB.connect_material_property(e, pin, prop): raise RuntimeError(f'output {prop}')


def const(mat, v, x=-600, y=0):
    return node(mat, unreal.MaterialExpressionConstant, x, y, r=v)


def texture(name, normal=False, srgb=True):
    t = unreal.AssetImportTask()
    t.filename = str(SOURCE / f'{name}.png'); t.destination_path = DEST; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.save = False
    TOOLS.import_asset_tasks([t])
    tex = unreal.load_asset(f'{DEST}/{name}')
    if not isinstance(tex, unreal.Texture2D): raise RuntimeError(f'Texture import failed: {name}')
    if normal:
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('flip_green_channel', True)          # Blender bakes OpenGL (+Y) normals
    elif not srgb: tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property('srgb', srgb and not normal)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False)
    return tex


tex_d = texture('T_BlueDragon_D')
tex_n = texture('T_BlueDragon_N', normal=True)
tex_orm = texture('T_BlueDragon_ORM', srgb=False)


def material(name, build):
    path = f'{DEST}/{name}'
    if ASSETS.does_asset_exist(path): ASSETS.delete_asset(path)
    mat = TOOLS.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('used_with_skeletal_mesh', True)
    build(mat)
    LIB.recompile_material(mat)
    ASSETS.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def vcol(mat): return node(mat, unreal.MaterialExpressionVertexColor, -900, 0)


def times(mat, a, k):
    m = node(mat, unreal.MaterialExpressionMultiply, -500, 0); link(a, m, 'A'); link(node(mat, unreal.MaterialExpressionConstant3Vector, -700, 150, constant=unreal.LinearColor(*k, 1)), m, 'B'); return m


def skin(mat):
    d = node(mat, unreal.MaterialExpressionTextureSample, -1100, -200, texture=tex_d)
    n = node(mat, unreal.MaterialExpressionTextureSample, -1100, 150, texture=tex_n, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = node(mat, unreal.MaterialExpressionTextureSample, -1100, 500, texture=tex_orm, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    out(d, MP.MP_BASE_COLOR, 'RGB'); out(n, MP.MP_NORMAL, 'RGB'); out(orm, MP.MP_ROUGHNESS, 'G'); out(orm, MP.MP_AMBIENT_OCCLUSION, 'R'); out(const(mat, .5, -400, 400), MP.MP_SPECULAR)


def horn(mat): out(vcol(mat), MP.MP_BASE_COLOR); out(const(mat, .42), MP.MP_ROUGHNESS); out(const(mat, .5), MP.MP_SPECULAR)


def membrane(mat):
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); mat.set_editor_property('two_sided', True); v = vcol(mat)
    out(v, MP.MP_BASE_COLOR); out(times(mat, v, (1.1, .75, .8)), MP.MP_SUBSURFACE_COLOR); out(const(mat, .5), MP.MP_ROUGHNESS); out(const(mat, .4), MP.MP_SPECULAR)


def eye(mat): v = vcol(mat); out(v, MP.MP_BASE_COLOR); out(times(mat, v, (.35, .35, .35)), MP.MP_EMISSIVE_COLOR); out(const(mat, .08), MP.MP_ROUGHNESS); out(const(mat, .8), MP.MP_SPECULAR)


materials = {'Skin': material('M_BlueDragonSkin', skin), 'Horn': material('M_BlueDragonHorn', horn), 'Membrane': material('M_BlueDragonMembrane', membrane), 'Eye': material('M_BlueDragonEye', eye)}

options = unreal.FbxImportUI()
options.import_mesh = True
options.import_as_skeletal = True
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
options.automated_import_should_detect_type = False
options.import_materials = options.import_textures = options.import_animations = False
options.create_physics_asset = False
options.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose', True)
options.skeletal_mesh_import_data.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE)
task = unreal.AssetImportTask()
task.filename = str(SOURCE / 'SK_BlueDragon.fbx'); task.destination_path = DEST; task.destination_name = 'SK_BlueDragon'
task.automated = True; task.replace_existing = True; task.save = True; task.options = options
TOOLS.import_asset_tasks([task])
mesh = unreal.load_asset(f'{DEST}/SK_BlueDragon')
if not isinstance(mesh, unreal.SkeletalMesh): raise RuntimeError('Blue dragon mesh is not skeletal')
mats = mesh.get_editor_property('materials')
for index, m in enumerate(mats):
    slot = str(m.get_editor_property('material_slot_name')).split('.')[0]
    if slot not in materials: raise RuntimeError(f'Unexpected blue dragon slot {slot}')
    m.material_interface = materials[slot]
    mats[index] = m
mesh.set_editor_property('materials', mats)
sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
lod_ok = sub.regenerate_lod(mesh, 4, True, False)
ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
ASSETS.save_loaded_asset(mesh.get_editor_property('skeleton'), only_if_is_dirty=False)
box = mesh.get_bounds().box_extent
lods = [sub.get_num_verts(mesh, i) for i in range(sub.get_lod_count(mesh))]
skel = mesh.get_editor_property('skeleton')
unreal.log(f'CHUCK_BLUE_DRAGON_IMPORTED slots={[str(m.get_editor_property("material_slot_name")) for m in mesh.get_editor_property("materials")]} '
           f'extent=({box.x:.1f},{box.y:.1f},{box.z:.1f}) lod_verts={lods} lod_ok={lod_ok}')
unreal.log('CHUCK_BLUE_DRAGON_IMPORT_READY')
