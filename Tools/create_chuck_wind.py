"""The desert's wind on Chuck (Claude, 2026-12-23; docs/regions/DESERT-SAND-IDEAS.md 8: "his jacket hem and fur ruffle with each gust").

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  MPC_ChuckWind      (/Game/Art/Desert) Wind = (direction x, y in the world, strength 0..1), set by ADesertSandFx; 0 outside the desert.
  M_ChuckJacketWind  (/Game/Art/Desert) his own three texture maps as M_Chuck_V1 wires them, with the jacket's lower part blown along
                     the wind; put on his Jacket and Seam slots while he is in the desert (M_Chuck_V1 itself is not touched).
  M_Fur              (/Game/Characters/Chuck/V1) nodes added, none removed: a paler band runs through the coat with the gusts, as wind
                     parts it. At strength 0 the colour is exactly what it was. Added once (found again by its description).
"""
import unreal

LIB = unreal.MaterialEditingLibrary; ASSETS = unreal.EditorAssetLibrary; TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty; F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
V1 = '/Game/Characters/Chuck/V1'; DEST = '/Game/Art/Desert'
MARK = 'desert wind ruffle'


def node(m, cls, **props):
    n = LIB.create_material_expression(m, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin, out=''):
    if not LIB.connect_material_expressions(a, out, b, pin): raise RuntimeError(f'link {a.get_name()} -> {b.get_name()}.{pin}')


def custom(m, code, inputs, kind, desc=''):
    args = []
    for name in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
    c = node(m, unreal.MaterialExpressionCustom, code=code, inputs=args, output_type=kind, desc=desc)
    for name, (e, pin) in inputs.items(): link(e, c, name, pin)
    return c


path = f'{DEST}/MPC_ChuckWind'
mpc = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset('MPC_ChuckWind', DEST, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
if [str(x.get_editor_property('parameter_name')) for x in mpc.get_editor_property('vector_parameters')] != ['Wind']:
    x = unreal.CollectionVectorParameter(); x.set_editor_property('parameter_name', 'Wind'); x.set_editor_property('default_value', unreal.LinearColor(1, 0, 0, 0))
    mpc.set_editor_property('vector_parameters', [x])
ASSETS.save_loaded_asset(mpc, only_if_is_dirty=False)


def wind(m): return (node(m, unreal.MaterialExpressionCollectionParameter, collection=mpc, parameter_name='Wind'), '')
def world(m): return (node(m, unreal.MaterialExpressionWorldPosition), '')


# The jacket: held at the shoulders (local z 42 cm), free at the hem (23 cm). On the lee side of him it streams out and lifts, on the
# windward side it is pressed to him and only shivers.
BLOW = r"""
float free_=saturate((41.-L.z)/18.);free_*=free_;
float2 w=W.xy;float2 r=P.xy-A.xy;float side=dot(r/max(length(r),1.),w);
float lee=pow(saturate(side*.5+.5),1.5),s=W.z;
float ph=dot(P.xy,w)*.32+L.z*.22;
float wave=sin(T*10.-ph)*.6+sin(T*17.3-ph*1.7+1.3)*.4;
float slow=.75+.25*sin(T*2.1+1.);
float3 o=float3(w,0)*(2.6*slow+1.1*wave)*lee+float3(-w.y,w.x,0)*.45*wave*(.4+.6*lee)+float3(0,0,1)*(1.1*slow+.5*wave)*lee;
return o*free_*s;
"""
path = f'{DEST}/M_ChuckJacketWind'
m = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset('M_ChuckJacketWind', DEST, unreal.Material, unreal.MaterialFactoryNew())
if LIB.get_num_material_expressions(m) == 0:
    LIB.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    v1 = unreal.load_asset(f'{V1}/M_Chuck_V1'); m.set_editor_property('two_sided', v1.get_editor_property('two_sided'))
    ST = unreal.MaterialSamplerType
    for role, kind, wires in (('BaseColor', ST.SAMPLERTYPE_COLOR, (('RGB', P.MP_BASE_COLOR),)), ('Normal', ST.SAMPLERTYPE_NORMAL, (('RGB', P.MP_NORMAL),)),
                              ('ORM', ST.SAMPLERTYPE_MASKS, (('R', P.MP_AMBIENT_OCCLUSION), ('G', P.MP_ROUGHNESS), ('B', P.MP_METALLIC)))):
        t = node(m, unreal.MaterialExpressionTextureSample, texture=unreal.load_asset(f'{V1}/Textures/T_Chuck_{role}'), sampler_type=kind)
        for pin, prop in wires:
            if not LIB.connect_material_property(t, pin, prop): raise RuntimeError(f'{role}/{pin}')
    c = custom(m, BLOW, {'L': (node(m, unreal.MaterialExpressionPreSkinnedPosition), ''), 'P': world(m), 'A': (node(m, unreal.MaterialExpressionActorPositionWS), ''),
                         'W': wind(m), 'T': (node(m, unreal.MaterialExpressionTime), '')}, F3)
    if not LIB.connect_material_property(c, '', P.MP_WORLD_POSITION_OFFSET): raise RuntimeError('WPO')
LIB.recompile_material(m); ASSETS.save_loaded_asset(m, only_if_is_dirty=False); unreal.log('CHUCK_WIND_MATERIAL M_ChuckJacketWind')

RUFFLE = r"""
float2 w=W.xy;float a=dot(P.xy,w),b=dot(P.xy,float2(-w.y,w.x));
float q=a*.16-T*5.5+.9*sin(b*.21+P.z*.17)+.6*sin(P.z*.31+T*1.7);
float band=pow(.5+.5*sin(q),3.);float fine=.5+.5*sin(a*.71+b*.53+P.z*.6-T*13.);
return 1.+W.z*(.55*band+.18*fine*band-.12);
"""
fur = unreal.load_asset(f'{V1}/M_Fur'); was = LIB.get_material_property_input_node(fur, P.MP_BASE_COLOR)
if MARK in str(was.get_editor_property('desc')): unreal.log('CHUCK_WIND_MATERIAL M_Fur already has it')
else:
    c = custom(fur, RUFFLE, {'P': world(fur), 'W': wind(fur), 'T': (node(fur, unreal.MaterialExpressionTime), '')}, F1)
    mul = node(fur, unreal.MaterialExpressionMultiply, desc=MARK); link(was, mul, 'A'); link(c, mul, 'B')
    if not LIB.connect_material_property(mul, '', P.MP_BASE_COLOR): raise RuntimeError('M_Fur base colour')
    LIB.recompile_material(fur); ASSETS.save_loaded_asset(fur, only_if_is_dirty=False); unreal.log('CHUCK_WIND_MATERIAL M_Fur')
unreal.log('CHUCK_WIND_READY')
