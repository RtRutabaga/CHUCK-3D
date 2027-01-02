"""Import the Collided Desert's orc and (2026-12-22) knight; -ChuckDesertOnly=SK_Knight imports just one; (Tools/build_desert_creatures.py) into /Game/Art/Desert/Creatures (Claude, 2026-12-16;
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
    LIB.set_material_instance_scalar_parameter_value(mi, 'Tiling', (100. if mesh_key == 'SK_Orc' else UV[mesh_key]['uv_cm']) / detail_cm)
    for k, v in params.items():
        if isinstance(v, tuple): LIB.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*v, 1))
        else: LIB.set_material_instance_scalar_parameter_value(mi, k, v)
    LIB.update_material_instance(mi)
    ASSETS.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


BONE_N = '/Game/Characters/Skeleton/T_SkeletonBone_N'
def orc_instance(): return instance('MI_Orc', 'SK_Orc', BONE_N, 5., {'Gamma': 2.2, 'Roughness': .58, 'DetailStrength': .3, 'GlowColor': (1., .6, .2), 'GlowStrength': 6.})


def set_slots(mesh, mat):
    if isinstance(mat, dict):   # by the slot's name
        mats = mesh.get_editor_property('materials')
        for i, m in enumerate(mats):
            slot = str(m.get_editor_property('material_slot_name')).split('.')[0]
            if slot not in mat: raise RuntimeError(f'unexpected slot {slot}')
            m.material_interface = mat[slot]; mats[i] = m
        mesh.set_editor_property('materials', mats); return
    key = 'materials' if isinstance(mesh, unreal.SkeletalMesh) else 'static_materials'
    mats = mesh.get_editor_property(key)
    for i, m in enumerate(mats):
        m.material_interface = mat; mats[i] = m
    mesh.set_editor_property(key, mats)


ONLY = [n for a in unreal.SystemLibrary.get_command_line().split() if a.lower().startswith('-chuckdesertonly=') for n in a.split('=', 1)[1].strip('"').split(',') if n]
def wanted(name): return not ONLY or name in ONLY


# (2026-12-22, E5) the knight's own master: the same vertex-colour albedo, but vertex alpha is how much is metal (steel 1,
# gilt .95, cloth and leather 0), so the plate takes the desert sky and sun as metal does.
KNIGHT_CODE = r'''
float3 c=pow(max(VC.rgb,0.0001),Gamma);
Base=c;
float2 n2=Texture2DSample(D,DSampler,UV*Tiling).rg*2-1;
Nrm=normalize(float3(n2*Strength*(1-.7*VA),1));
Rgh=lerp(RoughCloth,RoughMetal,VA);
return VA;
'''


def knight_master():
    path = f'{DEST}/M_DesertKnight'
    mat = unreal.load_asset(path)
    if mat: LIB.delete_all_material_expressions(mat)
    else: mat = TOOLS.create_asset('M_DesertKnight', DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('used_with_skeletal_mesh', True)
    F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    def node(cls, **props):
        n = LIB.create_material_expression(mat, cls)
        for k, v in props.items(): n.set_editor_property(k, v)
        return n
    def sca(name, v): return node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)
    tex = node(unreal.MaterialExpressionTextureObjectParameter, parameter_name='Detail',
               texture=unreal.load_asset(BONE_N), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    vc = node(unreal.MaterialExpressionVertexColor)
    inputs = {'VC': (vc, ''), 'VA': (vc, 'A'), 'UV': (node(unreal.MaterialExpressionTextureCoordinate), ''), 'D': (tex, ''),
              'Gamma': (sca('Gamma', 2.2), ''), 'Tiling': (sca('Tiling', 30.), ''), 'Strength': (sca('DetailStrength', .3), ''),
              'RoughCloth': (sca('RoughCloth', .75), ''), 'RoughMetal': (sca('RoughMetal', .3), '')}
    args = []
    for name in inputs:
        i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
    outs = []
    for name, typ in (('Base', F3), ('Nrm', F3), ('Rgh', F1)):
        o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', typ); outs.append(o)
    c = node(unreal.MaterialExpressionCustom, code=KNIGHT_CODE, inputs=args, output_type=F1, additional_outputs=outs)
    for name, (expr, pin) in inputs.items():
        if not LIB.connect_material_expressions(expr, pin, c, name): raise RuntimeError(f'link {name}')
    for prop, pin in ((unreal.MaterialProperty.MP_METALLIC, ''), (unreal.MaterialProperty.MP_BASE_COLOR, 'Base'),
                      (unreal.MaterialProperty.MP_NORMAL, 'Nrm'), (unreal.MaterialProperty.MP_ROUGHNESS, 'Rgh')):
        if not LIB.connect_material_property(c, pin, prop): raise RuntimeError(f'output {prop}')
    LIB.recompile_material(mat)
    ASSETS.save_loaded_asset(mat, only_if_is_dirty=False)
    mi = unreal.load_asset(f'{DEST}/MI_Knight') or TOOLS.create_asset('MI_Knight', DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property('parent', mat)
    LIB.set_material_instance_scalar_parameter_value(mi, 'Tiling', UV['SK_Knight']['uv_cm'] / 5.)
    LIB.update_material_instance(mi)
    ASSETS.save_loaded_asset(mi, only_if_is_dirty=False)
    # (2027-01-02) the sword's blade: the same master, polished and all but free of the grain
    blade = unreal.load_asset(f'{DEST}/MI_KnightBlade') or TOOLS.create_asset('MI_KnightBlade', DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    blade.set_editor_property('parent', mat)
    for k, v in (('Tiling', UV['SK_Knight']['uv_cm'] / 9.), ('DetailStrength', .05), ('RoughMetal', .3), ('RoughCloth', .36)): LIB.set_material_instance_scalar_parameter_value(blade, k, v)
    LIB.update_material_instance(blade)
    ASSETS.save_loaded_asset(blade, only_if_is_dirty=False)
    return {'Skin': mi, 'Blade': blade}


skeleton = unreal.load_asset('/Game/Characters/Skeleton/SK_TempleSkeleton').get_editor_property('skeleton')


def import_one(name, mat):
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
    t.filename = str(SOURCE / f'{name}.fbx'); t.destination_path = DEST; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.save = False; t.options = o
    TOOLS.import_asset_tasks([t])
    mesh = unreal.load_asset(f'{DEST}/{name}')
    if not isinstance(mesh, unreal.SkeletalMesh) or mesh.get_editor_property('skeleton') != skeleton:
        raise RuntimeError(f'{name}: not a skeletal mesh on the temple skeleton')
    set_slots(mesh, mat)
    lod_ok = False
    try:
        lod_ok = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 3, True, False)
    except Exception as e:
        unreal.log_warning(f'CHUCK_DESERT_CREATURE_LOD_FAILED {name} {e}')
    ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
    box = mesh.get_bounds().box_extent
    unreal.log(f'CHUCK_DESERT_CREATURE_IMPORTED {name} extent=({box.x:.0f},{box.y:.0f},{box.z:.0f}) lod_ok={lod_ok}')


# (2026-12-27) the orcs of Tools/build_desert_orcs.py: the townspeople's skin, eye and cloth masters (Tools/import_npc_humans.py,
# loaded for its functions), each slot its own instance; what is bone keeps the creatures' vertex-colour material.
ORCS = json.loads((SOURCE / 'orcs.json').read_text()) if (SOURCE / 'orcs.json').exists() else {}


# (the desert's low sun is orange: the skin as painted read as mustard in it, so it is held back in the red here)
ORC_SKIN = (.82, .94, .9)


def orc_slots(name, slots, kit):
    out = {}
    for slot, i in slots.items():
        if i['type'] == 'bone': out[slot] = orc_instance()
        elif i['type'] == 'fabric':
            diff, arm, nor = kit.fabric_textures(i['fabric'], kit.CLOTH)
            out[slot] = kit.instance(f'MI_Orc_{slot}', DEST, unreal.load_asset(f'{kit.DEST}/M_HumanFabric'), {'Diffuse': diff, 'ARM': arm, 'Normal': nor}, i['tint'], i['gain'])
        else:
            tex = kit.texture(SOURCE / i['texture'], DEST); parent = unreal.load_asset(f"{kit.DEST}/{'M_HumanSkin' if i['type'] == 'skin' else 'M_HumanEye'}")
            out[slot] = kit.instance(f'MI_Orc_{slot}', DEST, parent, {'Diffuse': tex}, ORC_SKIN if i['type'] == 'skin' else i.get('tint'), vectors={'SubsurfaceColor': (.3, .5, .3)} if i['type'] == 'skin' else None)
            if i['type'] == 'skin':
                for k, v in (('Roughness', .5), ('Scatter', .12), ('DetailStrength', 1.)): LIB.set_material_instance_scalar_parameter_value(out[slot], k, v)
                ASSETS.save_loaded_asset(out[slot], only_if_is_dirty=False)
    return out


if any(wanted(n) for n in ORCS):
    import importlib.util, os
    os.environ['CHUCK_HUMANS_ONLY'] = 'none'
    _s = importlib.util.spec_from_file_location('npc_import', ROOT / 'Tools/import_npc_humans.py'); kit = importlib.util.module_from_spec(_s); _s.loader.exec_module(kit)
    for n, info in ORCS.items():
        if wanted(n): import_one(n, orc_slots(n, info['slots'], kit))
if wanted('SK_Knight'): import_one('SK_Knight', knight_master())
