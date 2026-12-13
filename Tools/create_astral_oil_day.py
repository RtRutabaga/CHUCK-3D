"""(2026-12-13) The Astral's upright oil veil for daylight: M_AstralOilDay, the pantry's M_AstralOilMist (create_rupture_mist.py)
with the same moving film, a little brighter so it still reads, faintly, against the day city's sky and stone (2026-12-13: a first, stronger pass
was garish rainbow sheets; this keeps the pantry's faint, see-through film). Used round
the city's collided ground and its Astral blocks (CityDay.cpp OilVeil). Run: UnrealEditor-Cmd <uproject>
-ExecutePythonScript=Tools/create_astral_oil_day.py"""
import unreal
lib = unreal.MaterialEditingLibrary
folder, name = '/Game/Art/Materials', 'M_AstralOilDay'
path = f'{folder}/{name}'
mat = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
if not mat:
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided', True)
mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
uv = lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate)
clock = lib.create_material_expression(mat, unreal.MaterialExpressionTime)
field = lib.create_material_expression(mat, unreal.MaterialExpressionCustom)
inputs = []
for key in ('UV', 'T'):
    item = unreal.CustomInput(); item.set_editor_property('input_name', key); inputs.append(item)
field.set_editor_property('inputs', inputs)
field.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT4)
field.set_editor_property('code', r'''
float2 q=UV;float rise=q.y-T*.09;
float warp=sin(q.x*19+sin(rise*8)*1.5)+cos(rise*13-q.x*11-T*.13);
float phase=warp*1.6+q.x*9+rise*7;
float3 film=.5+.5*cos(phase+float3(0,2.1,4.2));
float ends=smoothstep(0,.12,q.x)*(1-smoothstep(.88,1,q.x));
float fade=smoothstep(0,.05,q.y)*pow(saturate(1-q.y),1.6);
float threads=pow(saturate(.5+.5*sin(phase*2.1)),2);
float3 col=lerp(float3(.07,.02,.16),film*float3(.55,.42,.7),.55);
return float4(col*1.3,ends*fade*(.09+.17*threads));
''')
lib.connect_material_expressions(uv, '', field, 'UV'); lib.connect_material_expressions(clock, '', field, 'T')
rgb = lib.create_material_expression(mat, unreal.MaterialExpressionComponentMask)
alpha = lib.create_material_expression(mat, unreal.MaterialExpressionComponentMask)
for channel in ('r', 'g', 'b', 'a'):
    rgb.set_editor_property(channel, channel != 'a'); alpha.set_editor_property(channel, channel == 'a')
lib.connect_material_expressions(field, '', rgb, ''); lib.connect_material_expressions(field, '', alpha, '')
lib.connect_material_property(rgb, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.connect_material_property(alpha, '', unreal.MaterialProperty.MP_OPACITY)
lib.recompile_material(mat)
if not unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False): raise RuntimeError(path)
unreal.log('CHUCK_ASTRAL_OIL_DAY_READY')
