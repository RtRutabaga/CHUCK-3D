"""The Deepwood bog's hands' material (Claude, 2026-12-05; docs/regions/FEYWILD-BOG.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  M_FeyBogHand  opaque, lit: the hands and arms that reach out of the bog (procedural meshes built each frame in
                FeyBog.cpp). Base colour is the vertex colour (stored ten times over, scaled back here so the near-black
                keeps its precision); low roughness and a high specular so they read as wet, streaming bog water.
Only this asset is created. To rebuild it, delete the .uasset first (clearing a loaded material's graph crashes UE 5.7).
"""
import unreal

DEST = '/Game/Art/Feywild/Creatures/Bog'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)


def build():
    path = f'{DEST}/M_FeyBogHand'
    if ASSETS.does_asset_exist(path):
        print('CHUCK_FEY_BOG_MATERIAL kept (delete it to rebuild)')
        return
    mat = TOOLS.create_asset('M_FeyBogHand', DEST, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property('used_with_skeletal_mesh', False)

    def node(cls, **props):
        e = LIB.create_material_expression(mat, cls)
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    vc = node(unreal.MaterialExpressionVertexColor)
    k = node(unreal.MaterialExpressionConstant, r=0.1)
    mul = node(unreal.MaterialExpressionMultiply)
    rough = node(unreal.MaterialExpressionConstant, r=0.16)
    spec = node(unreal.MaterialExpressionConstant, r=0.7)
    if not LIB.connect_material_expressions(vc, '', mul, 'A'): raise RuntimeError('M_FeyBogHand: vc')
    if not LIB.connect_material_expressions(k, '', mul, 'B'): raise RuntimeError('M_FeyBogHand: scale')
    Pm = unreal.MaterialProperty
    if not LIB.connect_material_property(mul, '', Pm.MP_BASE_COLOR): raise RuntimeError('M_FeyBogHand: base')
    if not LIB.connect_material_property(rough, '', Pm.MP_ROUGHNESS): raise RuntimeError('M_FeyBogHand: roughness')
    if not LIB.connect_material_property(spec, '', Pm.MP_SPECULAR): raise RuntimeError('M_FeyBogHand: specular')
    LIB.recompile_material(mat)
    ASSETS.save_loaded_asset(mat, only_if_is_dirty=False)
    print('CHUCK_FEY_BOG_MATERIAL built')


build()
