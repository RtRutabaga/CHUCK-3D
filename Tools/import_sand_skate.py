"""Import the desert's sand skate (Tools/build_sand_skate.py) into /Game/Art/Desert/Skate (Claude, 2026-12-29; docs/regions/SAND-SKATE.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  SK_SandSkate   a skeletal mesh on a skeleton of its own (SKEL_SandSkate); posed in code (SandSkate.cpp, a poseable mesh).
  M_SandSkate    its skin: the vertex colours, a fine grain from the desert's own sand normal (T_aerial_beach_01_nor_dx,
                 already imported; only loaded here) laid on in its rest space so that it does not swim, sand (or, on the
                 snow, frost) lying on what faces up, and the ripple that swims it run down its wings from nose to tail
                 (Wave: cm, Phase: radians, both set by the game).
Only these assets are created or replaced. To rebuild the material delete its .uasset first.
"""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'SourceAssets/Enemies/Desert/Skate'
DEST = '/Game/Art/Desert/Skate'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
ASSETS.make_directory(DEST)
SKIN = r"""
float3 n=normalize(LN);float3 w=pow(abs(n),4.);w/=dot(w,1);
float2 a=Texture2DSample(NM,NMSampler,P.yz/Scale).rg*2-1,b=Texture2DSample(NM,NMSampler,P.xz/Scale).rg*2-1,c=Texture2DSample(NM,NMSampler,P.xy/Scale).rg*2-1;
float3 dn=float3(0,a.x,a.y)*w.x+float3(b.x,0,b.y)*w.y+float3(c.x,c.y,0)*w.z;
float eye=saturate((VA-.5)*2);float grain=saturate(.5+2.*(dn.x+dn.y));
float3 col=VC.rgb*lerp(.86,1.1,grain);
float up=saturate(n.z*1.6-.5);float lie=saturate(Dusting*up*(.35+.9*grain)-.12);
col=lerp(col,lerp(float3(.46,.29,.145),float3(.78,.82,.88),Frost),lie*.75*(1-eye));
Rough=lerp(lerp(.62,.88,lie),.08,eye);
DN=dn*NStr*(1-eye);
return col;
"""
WAVE = r"""
float e=smoothstep(12.,40.,abs(P.y))*smoothstep(-46.,-34.,P.x);
return float3(0,0,Wave*e*sin(Phase+P.x*.115)+Wave*.35*e*sin(Phase*2.+P.x*.23+1.));
"""


def material():
    mat = unreal.load_asset(f'{DEST}/M_SandSkate')
    if mat: unreal.log('CHUCK_SKATE_MATERIAL_KEPT'); return mat
    mat = TOOLS.create_asset('M_SandSkate', DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('tangent_space_normal', False); mat.set_editor_property('used_with_skeletal_mesh', True); mat.set_editor_property('two_sided', True)
    def node(cls, **props):
        e = LIB.create_material_expression(mat, cls)
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def scalar(name, v): return node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)
    def interp(e): v = node(unreal.MaterialExpressionVertexInterpolator); LIB.connect_material_expressions(e, '', v, ''); return v
    def custom(code, inputs, outs=()):
        args = []
        for name in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
        extra = []
        for name, typ in outs: o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', typ); extra.append(o)
        c = node(unreal.MaterialExpressionCustom, code=code, inputs=args, output_type=F3, additional_outputs=extra)
        for name, e in inputs.items():
            ok = LIB.connect_material_expressions(e[0], e[1], c, name) if isinstance(e, tuple) else LIB.connect_material_expressions(e, '', c, name)
            if not ok: raise RuntimeError(f'M_SandSkate: link {name}')
        return c
    def to_world(e, out=''):
        t = node(unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        LIB.connect_material_expressions(e, out, t, ''); return t
    grain = unreal.load_asset('/Game/Art/Desert/Tex/T_aerial_beach_01_nor_dx')
    if not grain: raise RuntimeError('T_aerial_beach_01_nor_dx missing')
    vc = node(unreal.MaterialExpressionVertexColor); pos, nrm = node(unreal.MaterialExpressionPreSkinnedPosition), node(unreal.MaterialExpressionPreSkinnedNormal)
    skin = custom(SKIN, {'P': interp(pos), 'LN': interp(nrm), 'VC': vc, 'VA': (vc, 'A'), 'NM': node(unreal.MaterialExpressionTextureObject, texture=grain, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL),
                         'Scale': scalar('Scale', 26.), 'NStr': scalar('NormalStrength', .7), 'Dusting': scalar('Dusting', .5), 'Frost': scalar('Frost', 0.)}, (('Rough', F1), ('DN', F3)))
    add = node(unreal.MaterialExpressionAdd); LIB.connect_material_expressions(node(unreal.MaterialExpressionVertexNormalWS), '', add, 'A'); LIB.connect_material_expressions(to_world(skin, 'DN'), '', add, 'B')
    norm = node(unreal.MaterialExpressionNormalize); LIB.connect_material_expressions(add, '', norm, '')
    wave = custom(WAVE, {'P': pos, 'Wave': scalar('Wave', 1.5), 'Phase': scalar('Phase', 0.)})
    M = unreal.MaterialProperty
    for e, pin, prop in ((skin, '', M.MP_BASE_COLOR), (skin, 'Rough', M.MP_ROUGHNESS), (norm, '', M.MP_NORMAL), (to_world(wave), '', M.MP_WORLD_POSITION_OFFSET), (node(unreal.MaterialExpressionConstant, r=.35), '', M.MP_SPECULAR)):
        if not LIB.connect_material_property(e, pin, prop): raise RuntimeError(f'M_SandSkate: output {prop}')
    LIB.recompile_material(mat); ASSETS.save_loaded_asset(mat, only_if_is_dirty=False); return mat


mat = material(); o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH; o.automated_import_should_detect_type = False
o.import_materials = o.import_textures = o.import_animations = False; o.create_physics_asset = False
skel = f'{DEST}/SKEL_SandSkate'; existing = unreal.load_asset(skel)
if existing: o.skeleton = existing
d = o.skeletal_mesh_import_data; d.set_editor_property('update_skeleton_reference_pose', True); d.set_editor_property('vertex_color_import_option', unreal.VertexColorImportOption.REPLACE); d.set_editor_property('normal_import_method', unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
t = unreal.AssetImportTask(); t.filename = str(SOURCE / 'SK_SandSkate.fbx'); t.destination_path = DEST; t.destination_name = 'SK_SandSkate'; t.automated = True; t.replace_existing = True; t.save = False; t.options = o
TOOLS.import_asset_tasks([t]); mesh = unreal.load_asset(f'{DEST}/SK_SandSkate')
if not isinstance(mesh, unreal.SkeletalMesh): raise RuntimeError('SK_SandSkate: not a skeletal mesh')
if not existing:
    if not ASSETS.rename_asset(mesh.get_editor_property('skeleton').get_path_name().split('.')[0], skel): raise RuntimeError('SK_SandSkate: skeleton rename')
    mesh = unreal.load_asset(f'{DEST}/SK_SandSkate')
mats = mesh.get_editor_property('materials')
for i, m in enumerate(mats): m.material_interface = mat; mats[i] = m
mesh.set_editor_property('materials', mats)
mesh.set_editor_property('positive_bounds_extension', unreal.Vector(30, 30, 60)); mesh.set_editor_property('negative_bounds_extension', unreal.Vector(10, 30, 20))
lod = False
try: lod = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 3, True, False)
except Exception as e: unreal.log_warning(f'CHUCK_SKATE_LOD_FAILED {e}')
ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False); ASSETS.save_loaded_asset(mesh.get_editor_property('skeleton'), only_if_is_dirty=False)
b = mesh.get_bounds().box_extent; unreal.log(f'CHUCK_SKATE_IMPORTED extent=({b.x:.0f},{b.y:.0f},{b.z:.0f}) lod_ok={lod}'); unreal.log('CHUCK_SKATE_READY')
