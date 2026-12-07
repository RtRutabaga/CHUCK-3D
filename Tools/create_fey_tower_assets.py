"""Zephyros' tower's interior materials (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md, slice 2).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  M_FeyTowerIn   opaque, lit, two-sided: everything inside the tower built in FeyTowerInside.cpp. Vertex alpha picks the
                 surface (kind = round((A*255-12)/25)); vertex RGB tints it:
                   0 stone blocks (grey_stone_path, mortar joints)   5 metal (brass, gold, iron: metallic)
                   1 floor planks (brown_planks_03)                  6 glow (crystal, orb, potions: emissive, swirling)
                   2 rough timber (rough_wood)                       7 stained glass (leaded cells, lit from outside)
                   3 cloth, paper, leather (plain, woven)            8 straw and twigs (streaked)
                   4 starred cloth (gold stars: banners, rug, bed)   9 feathers (vane lines)
                 Glow (scalar parameter, 1) scales every emissive kind.
  M_FeyVortex    translucent additive, unlit, two-sided: the vortex's ribbons and wisps (FeyTowerLife.cpp). UV.x along a ribbon (6 m a unit),
                 UV.y across it; vertex RGB its colour, A its strength. Flow (scalar) its speed.
  M_FeyCurtain   translucent, unlit, two-sided: the vestibule's blue curtain. UV.x across (folds), UV.y down from the rail;
                 it sways (world position offset, more toward the hem).
With CHUCK_FEY_ONLY=M_FeyTowerIn[,...] only those are rebuilt. A loaded material's graph is cleared and rebuilt.
"""
import os
import unreal

DEST = '/Game/Art/Feywild/Tower'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)
ONLY = [n.strip() for n in os.environ.get('CHUCK_FEY_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
SAMPLER = {'diffuse': unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 'nor_dx': unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
           'arm': unreal.MaterialSamplerType.SAMPLERTYPE_MASKS}


def node(mat, cls, **props):
    n = LIB.create_material_expression(mat, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin_b, pin_a=''):
    if not LIB.connect_material_expressions(a, pin_a, b, pin_b): raise RuntimeError(f'Material link failed: {pin_a} -> {pin_b}')


def out(expr, prop, pin=''):
    if not LIB.connect_material_property(expr, pin, prop): raise RuntimeError(f'Material output failed: {prop}')


def const(mat, v): return node(mat, unreal.MaterialExpressionConstant, r=v)


def tex(m, path, role): return node(m, unreal.MaterialExpressionTextureObject, texture=unreal.load_asset(path), sampler_type=SAMPLER[role])


def custom(m, code, inputs, kind=F3, extra=()):
    args = []
    for name in inputs:
        i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
    outs = []
    for name, typ in extra:
        o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', typ); outs.append(o)
    c = node(m, unreal.MaterialExpressionCustom, code=code, inputs=args, output_type=kind, additional_outputs=outs)
    for name, expr in inputs.items():
        if isinstance(expr, tuple): link(expr[0], c, name, expr[1])
        else: link(expr, c, name)
    return c


def material(name, build):
    if ONLY and name not in ONLY: return None
    path = f'{DEST}/{name}'
    mat = unreal.load_asset(path)
    if mat: LIB.delete_all_material_expressions(mat)
    else: mat = TOOLS.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    build(mat)
    LIB.recompile_material(mat)
    ASSETS.save_loaded_asset(mat, only_if_is_dirty=False)
    unreal.log(f'CHUCK_FEY_TOWER_MATERIAL {name}')
    return mat


NOISE = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
    float3 Tri(Texture2D t,SamplerState s,float3 p,float3 w,float sc){return Texture2DSample(t,s,p.yz/sc).rgb*w.x+Texture2DSample(t,s,p.xz/sc).rgb*w.y+Texture2DSample(t,s,p.xy/sc).rgb*w.z;}
};
Fn F;
'''

# Everything is projected from three sides in the component's frame (the tower is built in the map's frame, unturned), so no
# UV unwrapping is needed: P local position (cm), N the normal.
INSIDE = NOISE + r'''
float3 n=normalize(N);float3 w=pow(abs(n),4.);w/=dot(w,1);
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;
float3 base=tint;float rough=.8;float metal=0.;float3 glow=0;float3 dn=0;
// the plane of the face for patterns: u across, v up (or along the floor)
float3 t1=normalize(abs(n.z)>.9?float3(1,0,0):cross(float3(0,0,1),n)),t2=normalize(cross(n,t1));float2 fp=float2(dot(P,t1),dot(P,t2));
if(kind<.5){ // stone blocks, a giant's courses: 60 cm high, 90-140 long, staggered; mortar sunk and darker
 float3 c=F.Tri(SD,SDSampler,P,w,180.);float g=dot(c,float3(.3,.59,.11));
 float2 q=fp/float2(115.,60.);q.x+=.5*fmod(floor(q.y),2.);float2 id=floor(q),f=frac(q);
 float jn=min(min(f.x,1-f.x)*115.,min(f.y,1-f.y)*60.);float j=smoothstep(1.5,4.,jn);
 float h=F.H(id+tint.r*13.);
 base=lerp(float3(.5,.5,.48),float3(.86,.85,.8),saturate(g*1.6))*tint*lerp(.82,1.08,h)*lerp(.45,1.,j);
 base*=lerp(.85,1.,F.B(P.xy/70.+P.z/50.));
 rough=lerp(.95,.82,j);}
else if(kind<1.5){ // floor planks: long boards, the grain along x of the face's plane
 float2 q=fp/float2(1.,1.);
 float3 c=Texture2DSample(PD,PDSampler,q/220.).rgb;float3 a=Texture2DSample(PA,PASampler,q/220.).rgb;
 base=c*tint*1.25;rough=lerp(.55,.85,a.g);}
else if(kind<2.5){ // rough timber
 float3 c=F.Tri(WD,WDSampler,P,w,140.);base=c*tint*1.6;rough=.8;}
else if(kind<3.5){ // cloth, paper, leather: a fine weave and soft variation
 float wv=.92+.08*sin(fp.x*1.7)*sin(fp.y*1.7);
 base=tint*wv*lerp(.82,1.08,F.B(fp/40.));rough=.9;}
else if(kind<4.5){ // starred cloth: tint with scattered gold four-point stars
 float2 q=fp/55.;float2 id=floor(q),f=frac(q)-.5;float h=F.H(id+3.);f-=float2(F.H(id+7.)-.5,F.H(id+9.)-.5)*.4;
 float a=abs(f.x)*abs(f.y);float star=(h>.55)*(1.-smoothstep(.0006,.0016,a))*(1.-smoothstep(.18,.32,length(f)));
 base=lerp(tint*lerp(.85,1.05,F.B(fp/30.)),float3(.95,.68,.2),star);rough=lerp(.9,.35,star);metal=star*.8;}
else if(kind<5.5){ // metal
 base=tint;metal=1.;rough=lerp(.25,.5,F.B(P.xy/12.+P.z/9.));}
else if(kind<6.5){ // glow: crystal, orb, potion; a slow swirl inside, brighter to the middle of what faces the eye
 float s=F.B(P.xy/25.+P.z/31.+float2(T*.12,-T*.09))*.6+F.B(P.yz/9.-T*.2)*.4;
 base=tint*.2;rough=.1;glow=tint*(1.6+3.*s)*Glow;}
else if(kind<7.5){ // stained glass: leaded cells over a tall lancet, blue and teal with gold and violet
 float2 q=fp/34.;float2 id=floor(q);float d1=9,d2=9;float2 cid=0;
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float2 c=id+float2(x,y);float2 o=float2(F.H(c),F.H(c+5.1))*.8+.1;float d=length(q-c-o);if(d<d1){d2=d1;d1=d;cid=c;}else if(d<d2)d2=d;}
 float lead=smoothstep(.04,.09,d2-d1);float h=F.H(cid+1.7);
 float3 col=h<.5?float3(.08,.35,1.):h<.75?float3(.1,.75,.95):h<.9?float3(.95,.7,.2):float3(.45,.22,.9);
 col*=lerp(.6,1.2,F.H(cid+4.4));
 base=float3(.02,.02,.025);rough=.3;glow=col*lead*2.4*Glow*tint;}
else if(kind<8.5){ // straw and twigs: streaks along the face's u
 float s=F.N(float2(fp.x/18.,fp.y/1.6))*.6+F.N(float2(fp.x/7.,fp.y/.7))*.4;
 base=tint*lerp(.55,1.15,s);rough=.85;}
else{ // feathers: a pale vane with fine barbs off a shaft
 float barb=.85+.15*sin((fp.x+abs(fp.y)*1.6)*4.);base=tint*barb;rough=.7;}
Base=base;Rough=rough;Metal=metal;Glow3=glow;
return n;
'''


def inside(m):
    m.set_editor_property('two_sided', True)
    m.set_editor_property('tangent_space_normal', False)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, INSIDE, {'P': node(m, unreal.MaterialExpressionLocalPosition), 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'VC': vc, 'VA': (vc, 'A'),
                           'T': node(m, unreal.MaterialExpressionTime), 'Glow': node(m, unreal.MaterialExpressionScalarParameter, parameter_name='Glow', default_value=1.),
                           'SD': tex(m, '/Game/Art/Textures/PolyHaven/T_grey_stone_path_diff_2k', 'diffuse'),
                           'PD': tex(m, '/Game/Art/Textures/PolyHaven/T_brown_planks_03_diff_2k', 'diffuse'),
                           'PA': tex(m, '/Game/Art/Textures/PolyHaven/T_brown_planks_03_arm_2k', 'arm'),
                           'WD': tex(m, '/Game/Art/Textures/WeatheredTimber/T_rough_wood_diff_2k', 'diffuse')},
               extra=[('Base', F3), ('Rough', F1), ('Metal', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR, 'Base'); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_METALLIC, 'Metal'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3'); out(const(m, .35), P.MP_SPECULAR)


VORTEX = NOISE + r'''
float across=1.-abs(UV.y-.5)*2.;float edge=smoothstep(0.,.55,across);
float n=F.B(float2(UV.x*6.-T*Flow*.9,UV.y*2.+UV.x*.7))*.7+F.N(float2(UV.x*19.-T*Flow*1.7,UV.y*5.))*.3;
float streak=smoothstep(.35,.85,n);
return VC.rgb*edge*streak*VA*Strength;
'''


def vortex(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('two_sided', True)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, VORTEX, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'VC': vc, 'VA': (vc, 'A'), 'T': node(m, unreal.MaterialExpressionTime),
                           'Flow': node(m, unreal.MaterialExpressionScalarParameter, parameter_name='Flow', default_value=1.),
                           'Strength': node(m, unreal.MaterialExpressionScalarParameter, parameter_name='Strength', default_value=1.)})
    out(c, P.MP_EMISSIVE_COLOR)


CURTAIN = NOISE + r'''
float fold=.5+.5*sin(UV.x*44.+sin(UV.x*9.)*1.5);
float3 n=normalize(N);float fr=pow(1.-saturate(abs(dot(n,normalize(Cam)))),2.);
float shimmer=F.B(float2(UV.x*5.,UV.y*3.-T*.15));
float3 c=lerp(float3(.05,.32,.95),float3(.35,.75,1.),fold*.6+fr*.6)*(.7+.5*shimmer);
Op=saturate(.22+.22*fold+.35*fr)*smoothstep(1.,.96,UV.y);
return c*1.35;
'''
CURTAIN_MOVE = r'''
float k=UV.y*UV.y;float a=T*.9+UV.x*5.;
return float3(sin(a)*18.,cos(a*.7+1.3)*6.,0)*k;
'''


def curtain(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True)
    uv = node(m, unreal.MaterialExpressionTextureCoordinate); t = node(m, unreal.MaterialExpressionTime)
    c = custom(m, CURTAIN, {'UV': uv, 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'Cam': node(m, unreal.MaterialExpressionCameraVectorWS), 'T': t}, extra=[('Op', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')
    out(custom(m, CURTAIN_MOVE, {'UV': uv, 'T': t}), P.MP_WORLD_POSITION_OFFSET)


for name, fn in (('M_FeyTowerIn', inside), ('M_FeyVortex', vortex), ('M_FeyCurtain', curtain)):
    material(name, fn)
unreal.log('CHUCK_FEY_TOWER_ASSETS_DONE')
