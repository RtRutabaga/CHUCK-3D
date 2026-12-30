"""Waterdeep's prop kit (Tools/build_waterdeep_kit.py) into /Game/Art/Waterdeep/Kit (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding
CHUCK_WD_ONLY=SM_WdBench[,...] imports only those meshes. One master, M_WdProp (Color, Normal, ARM: occlusion, roughness, metal),
and an instance for each of the models' own materials; leaves on M_WdPropLeaf (two sided, light through them).
"""
from pathlib import Path
import os
import unreal

ROOT = Path(__file__).resolve().parents[1]; SRC = ROOT / 'SourceAssets/Props/Waterdeep/Kit'; DEST = '/Game/Art/Waterdeep/Kit'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType; TC = unreal.TextureCompressionSettings
ONLY = [n.strip() for n in os.environ.get('CHUCK_WD_ONLY', '').split(',') if n.strip()]
AGAIN = {n.strip() for n in os.environ.get('CHUCK_WD_AGAIN', '').split(',') if n.strip()}   # pictures to bring in anew
ASSETS.make_directory(DEST)
SOLID = {'SM_WdStatue', 'SM_WdPotTree', 'SM_WdPotLeaf', 'SM_WdWineBarrel', 'SM_WdBench', 'SM_WdPlanter', 'SM_WdBucket', 'SM_WdBasket', 'SM_WdBasketRound'}
LEAF = ('periwinkle', 'gazania', 'leaves', 'sails')


def load(path): return unreal.load_asset(path) if ASSETS.does_asset_exist(path) else None


def texture(stem, role):
    f = SRC / 'Tex' / f'{stem}_{role}.jpg'; name = f'T_{stem}_{role}'
    if not f.exists(): return None
    tex = load(f'{DEST}/{name}')
    if tex and name not in AGAIN: return tex
    AGAIN.discard(name)
    task = unreal.AssetImportTask(); task.filename = str(f); task.destination_path = DEST; task.destination_name = name; task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = load(f'{DEST}/{name}')
    tex.set_editor_property('srgb', role == 'diff')
    tex.set_editor_property('compression_settings', TC.TC_DEFAULT if role == 'diff' else TC.TC_NORMALMAP if role == 'nor_gl' else TC.TC_MASKS)
    if role == 'nor_gl': tex.set_editor_property('flip_green_channel', True)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); return tex


def master(name, leaf, fades=False):   # fades: it thins away by its first custom primitive float (the ships into the haze)
    m = load(f'{DEST}/{name}') or TOOLS.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    while LIB.get_num_material_expressions(m): LIB.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes', True); m.set_editor_property('two_sided', leaf or fades)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE if leaf else unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    def node(cls, **kw):
        n = LIB.create_material_expression(m, cls)
        for k, v in kw.items(): n.set_editor_property(k, v)
        return n
    def link(a, b, pin, pa=''):
        if not LIB.connect_material_expressions(a, pa, b, pin): raise RuntimeError(f'link {pa}->{pin}')
    def out(e, prop, pin=''):
        if not LIB.connect_material_property(e, pin, prop): raise RuntimeError(str(prop))
    def sample(p, tex, kind): return node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=p, texture=tex, sampler_type=kind)
    def scalar(p, v): return node(unreal.MaterialExpressionScalarParameter, parameter_name=p, default_value=v)
    def mul(a, b, pa='', pb=''): n = node(unreal.MaterialExpressionMultiply); link(a, n, 'A', pa); link(b, n, 'B', pb); return n
    c = sample('Color', texture('dutch_ship_medium_hull', 'diff'), ST.SAMPLERTYPE_COLOR)
    n = sample('Normal', texture('dutch_ship_medium_hull', 'nor_gl'), ST.SAMPLERTYPE_NORMAL)
    a = sample('ARM', texture('dutch_ship_medium_hull', 'arm'), ST.SAMPLERTYPE_MASKS)
    tint = node(unreal.MaterialExpressionVectorParameter, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    base = mul(c, tint, 'RGB'); out(base, P.MP_BASE_COLOR); out(n, P.MP_NORMAL, 'RGB')
    out(mul(a, scalar('RoughScale', 1.), 'G'), P.MP_ROUGHNESS)
    if leaf: out(mul(base, scalar('Through', .5)), P.MP_SUBSURFACE_COLOR)
    else: out(mul(a, scalar('MetalScale', 1.), 'B'), P.MP_METALLIC)
    if fades:
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
        f = node(unreal.MaterialExpressionScalarParameter, parameter_name='Seen', default_value=1., use_custom_primitive_data=True, primitive_data_index=0)
        d = node(unreal.MaterialExpressionMaterialFunctionCall); d.set_material_function(unreal.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA'))
        pins = [str(x) for x in LIB.get_material_expression_input_names(d)]; link(f, d, next(x for x in pins if x.startswith('Alpha'))); out(d, P.MP_OPACITY_MASK)
    LIB.recompile_material(m); ASSETS.save_loaded_asset(m, only_if_is_dirty=False); return m


HARD = master('M_WdProp', False); SOFT = master('M_WdPropLeaf', True); MADE = {}
SHIP = master('M_WdShip', False, True); SAIL = master('M_WdShipSail', True, True)


BLOSSOM = {'blossom_red': (.62, .035, .03), 'blossom_pink': (.74, .2, .33), 'blossom_white': (.8, .78, .7), 'blossom_yellow': (.8, .5, .05), 'blossom_violet': (.26, .13, .55)}


def instance(slot):
    if slot in MADE: return MADE[slot]
    name = f'MI_{slot}'; mi = load(f'{DEST}/{name}') or TOOLS.create_asset(name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property('parent', (SAIL if 'sails' in slot else SHIP) if 'ship' in slot else SOFT if any(k in slot for k in LEAF) else HARD)
    if slot == 'far_leaves': return unreal.load_asset('/Game/Art/Waterdeep/M_WdFarLeaf')
    if slot in BLOSSOM:   # a built flower head: one plain colour
        white = unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'); mi.set_editor_property('parent', SOFT)
        for k in ('Color', 'ARM'): LIB.set_material_instance_texture_parameter_value(mi, k, white)
        LIB.set_material_instance_texture_parameter_value(mi, 'Normal', unreal.load_asset('/Engine/EngineMaterials/DefaultNormal'))
        LIB.set_material_instance_vector_parameter_value(mi, 'Tint', unreal.LinearColor(*BLOSSOM[slot], 1)); LIB.set_material_instance_scalar_parameter_value(mi, 'RoughScale', .75)
        LIB.update_material_instance(mi); ASSETS.save_loaded_asset(mi, only_if_is_dirty=False); MADE[slot] = mi; return mi
    colour = texture(slot, 'diff')
    if not colour: raise RuntimeError(f'no picture for {slot}')
    arm = texture(slot, 'arm'); rough = None if arm else texture(slot, 'rough')
    LIB.set_material_instance_texture_parameter_value(mi, 'Color', colour)
    LIB.set_material_instance_texture_parameter_value(mi, 'Normal', texture(slot, 'nor_gl') or unreal.load_asset('/Engine/EngineMaterials/DefaultNormal'))
    LIB.set_material_instance_texture_parameter_value(mi, 'ARM', arm or rough or unreal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
    if not arm and not any(k in slot for k in LEAF): LIB.set_material_instance_scalar_parameter_value(mi, 'MetalScale', 0.)
    if not arm and not rough: LIB.set_material_instance_scalar_parameter_value(mi, 'RoughScale', .8)
    LIB.update_material_instance(mi); ASSETS.save_loaded_asset(mi, only_if_is_dirty=False); MADE[slot] = mi; return mi


for f in sorted(SRC.glob('*.fbx')):
    if ONLY and f.stem not in ONLY: continue
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH; o.automated_import_should_detect_type = False
    o.import_materials = False; o.import_textures = False; d = o.static_mesh_import_data; d.combine_meshes = True; d.auto_generate_collision = False
    d.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task = unreal.AssetImportTask(); task.filename = str(f); task.destination_path = DEST; task.destination_name = f.stem; task.automated = True; task.replace_existing = True; task.save = False; task.options = o
    TOOLS.import_asset_tasks([task]); mesh = load(f'{DEST}/{f.stem}')
    if not isinstance(mesh, unreal.StaticMesh): raise RuntimeError(f'{f.stem}: import failed')
    for i, s in enumerate(mesh.static_materials):
        slot = str(s.material_slot_name).split('.')[0]
        while slot[-4:-3] == '_' and slot[-3:].isdigit() and not (SRC / 'Tex' / f'{slot}_diff.jpg').exists(): slot = slot[:-4]   # (a second copy's name)
        mesh.set_material(i, instance(slot))
    if f.stem in SOLID: mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    b = mesh.get_bounds(); ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False)
    unreal.log(f'CHUCK_WD_KIT {f.stem} size={b.box_extent.x*2:.0f}x{b.box_extent.y*2:.0f}x{b.box_extent.z*2:.0f} z0={b.origin.z-b.box_extent.z:.0f} slots={len(mesh.static_materials)} solid={f.stem in SOLID}')


# --- a ship's wake (DockShips.cpp lays it out: u from her bow back three lengths, v across), its foam lying still on the water
WAKE = r"""
float u=UV.x,s=abs(UV.y*2-1),W=.13+.32*pow(max(u,1e-4),.85),y=s*W;
float2 p=P.xy/210.;float a=Texture2DSample(Fm,FmSampler,p).r,b=Texture2DSample(Fm,FmSampler,float2(p.y*.61+.3,-p.x*.61)).r;float lace=saturate(a*b*3.4);
float arm=saturate(1-abs(s-.80)/.17);arm*=arm*exp(-u*2.6)*.8;
float side=saturate(1-abs(y-.118)/.03)*step(u,.345)*(.35+.65*smoothstep(.345,.0,u));
float back=saturate(1-y/.13)*smoothstep(.29,.35,u)*exp(-(u-.3)*3.4)*.85;
float f=saturate((arm+side+back)*(.12+1.25*lace));
return f*Seen*(1-smoothstep(.75,1.,u))*.8;
"""
if not ONLY or any('Sail' in n for n in ONLY):
    m = unreal.load_asset('/Game/Art/Waterdeep/M_WdWake') if ASSETS.does_asset_exist('/Game/Art/Waterdeep/M_WdWake') else TOOLS.create_asset('M_WdWake', '/Game/Art/Waterdeep', unreal.Material, unreal.MaterialFactoryNew())
    while LIB.get_num_material_expressions(m): LIB.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    def mk(cls, **kw):
        n = LIB.create_material_expression(m, cls)
        for k, v in kw.items(): n.set_editor_property(k, v)
        return n
    def pin_named(n): i = unreal.CustomInput(); i.set_editor_property('input_name', n); return i
    c = mk(unreal.MaterialExpressionCustom, code=WAKE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1); c.set_editor_property('inputs', [pin_named(n) for n in ('UV', 'P', 'Fm', 'Seen')])
    for n, e in (('UV', mk(unreal.MaterialExpressionTextureCoordinate)), ('P', mk(unreal.MaterialExpressionWorldPosition)), ('Seen', mk(unreal.MaterialExpressionScalarParameter, parameter_name='Seen', default_value=1., use_custom_primitive_data=True, primitive_data_index=0)),
                 ('Fm', mk(unreal.MaterialExpressionTextureObject, texture=next(a for a in (unreal.load_asset('/Game/Art/Textures/Water/T_WaterFlow_01_Foam_Tiled'),) if a)))):
        if not LIB.connect_material_expressions(e, '', c, n): raise RuntimeError(n)
    LIB.connect_material_property(c, '', P.MP_OPACITY); LIB.connect_material_property(mk(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(.62, .68, .7, 1)), '', P.MP_EMISSIVE_COLOR)
    LIB.recompile_material(m); ASSETS.save_loaded_asset(m, only_if_is_dirty=False)
    for old in ('SM_WdShipFarA', 'SM_WdShipFarB', 'SM_WdShipHull', 'SM_WdShipRig'):   # what these three take the place of
        if ASSETS.does_asset_exist(f'{DEST}/{old}'): ASSETS.delete_asset(f'{DEST}/{old}')
unreal.log('CHUCK_WD_KIT_READY')
