"""The Collided Desert's materials, slice 1 (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding
CHUCK_DESERT_ONLY=M_DesertSand[,...] rebuilds only those. No new textures: the rock borrows Chult's CC0 cliff_side photo set
(Poly Haven, already in /Game/Art/ChultGorge) for its grain; everything else is drawn in the shader.

  M_DesertSand   the dunes. Wind ripples across the windward faces (crests across the wind, from the west a little north),
                 avalanche streaks down the slipfaces, heavier grains in the ripples' troughs; normals in world space.
  M_DesertRock   layered sandstone: its strata by height in the desert's own frame (so every butte's bands line up), desert varnish
                 streaking down the faces, sand lying on anything flat. Vertex alpha 0 is dressed stone (the ruins); RGB tints.
  M_DesertPaint  (slice 2) things made and grown: vertex RGB the albedo (sRGB), A the weave (1 hide and cloth: a fine woven grain
                 and a rougher face; 0 plain: wood, bone, leaves), a little world-space mottling; two-sided (leaves, tent walls).
  M_DesertWater  (slice 2) the oasis's pool: deep green-blue to a sandy shallow edge (vertex alpha the depth, 0 shore .. 1 deep),
                 slow wind ripples on its face, glossy.
  M_DesertSky    unlit dome: a clear late-afternoon sky, deep blue overhead to a pale dusty horizon, warm round the low sun.
                 SunDir (toward the sun) set by ADesertSetting.
"""
import os
import unreal

DEST = '/Game/Art/Desert'; GORGE = '/Game/Art/ChultGorge'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)
ONLY = [n.strip() for n in os.environ.get('CHUCK_DESERT_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1; F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def node(m, cls, **props):
    n = LIB.create_material_expression(m, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin_b, pin_a=''):
    if not LIB.connect_material_expressions(a, pin_a, b, pin_b): raise RuntimeError(f'Material link failed: {pin_a} -> {pin_b}')


def out(e, prop, pin=''):
    if not LIB.connect_material_property(e, pin, prop): raise RuntimeError(f'Material output failed: {prop}')


def const(m, v): return node(m, unreal.MaterialExpressionConstant, r=v)
def scalar(m, name, v): return node(m, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)
def vc(m): return node(m, unreal.MaterialExpressionVertexColor)
def wp(m):   # from the owner's origin (the desert lies 7,000 km out: the world's own position is too coarse there)
    s = node(m, unreal.MaterialExpressionSubtract); link(node(m, unreal.MaterialExpressionWorldPosition), s, 'A'); link(node(m, unreal.MaterialExpressionActorPositionWS), s, 'B'); return s
def tobj(m, path, kind=ST.SAMPLERTYPE_COLOR): return node(m, unreal.MaterialExpressionTextureObject, texture=unreal.load_asset(path), sampler_type=kind)


def custom(m, code, inputs, kind=F3, extra=()):
    args = []; outs = []
    for name in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
    for name, typ in extra: o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', typ); outs.append(o)
    c = node(m, unreal.MaterialExpressionCustom, code=code, inputs=args, output_type=kind, additional_outputs=outs)
    for name, e in inputs.items(): link(e[0], c, name, e[1]) if isinstance(e, tuple) else link(e, c, name)
    return c


def material(name, build):
    if ONLY and name not in ONLY: return
    mat = unreal.load_asset(f'{DEST}/{name}') if ASSETS.does_asset_exist(f'{DEST}/{name}') else None
    if mat: LIB.delete_all_material_expressions(mat)
    else: mat = TOOLS.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    build(mat); LIB.recompile_material(mat); ASSETS.save_loaded_asset(mat, only_if_is_dirty=False); unreal.log(f'CHUCK_DESERT_MATERIAL {name}')


NOISE = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
};
Fn F;
'''

# ---------------------------------------------------------------- the sand
SAND = NOISE + r'''
float3 n0=normalize(Vn);float2 p=P.xy;
float mac=F.B(p/2600.),mid=F.B(p/340.+5.);
float3 c=lerp(float3(.43,.26,.13),float3(.55,.36,.19),mac);c*=lerp(.94,1.05,mid);
float steep=saturate((1.-n0.z)/.22);           // 0 on the flat and the windward backs, 1 on a slipface
// wind ripples: crests across the wind, about 9 cm apart, warped; each a long gentle back and a short steep front
float2 w=normalize(float2(.97,-.24));
float u=dot(p,w)/9.5+F.N(p/70.)*3.2+F.N(p/19.)*1.1;
float px=length(float2(ddx(u),ddy(u)));float fade=saturate(1.6-px*2.2)*(1.-smoothstep(.45,.85,steep));
float r=frac(u);float h=r<.72?r/.72:(1.-r)/.28;float dh=(r<.72?1./.72:-1./.28)/9.5;
float amp=.3*fade*lerp(.6,1.15,F.N(p/400.));
float3 g=float3(w*dh*amp,0);
c*=lerp(1.,lerp(.94,1.03,h),fade);
// slipface: avalanche tongues down the face, finer and paler
float2 dn=normalize(n0.xy+1e-4);float2 ac=float2(-dn.y,dn.x);
float strk=F.N(float2(dot(p,ac)/38.,dot(p,dn)/420.));float t2=F.N(float2(dot(p,ac)/9.,dot(p,dn)/90.));
c=lerp(c,c*lerp(.92,1.07,strk)*float3(1.03,1.01,.98),steep);
g+=float3(ac*(t2-.5)*.12*steep,0);
// grains: a faint sparkle
float sp=step(.985,F.H(floor(p/.35)));
Rough=lerp(.9,.82,h*fade)-sp*.25;
WN=normalize(n0-g);
return c;
'''


def sand(m):
    m.set_editor_property('tangent_space_normal', False)
    c = custom(m, SAND, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .35), P.MP_SPECULAR)


# ---------------------------------------------------------------- the rock
ROCK = NOISE + r'''
float3 n0=normalize(Vn);float3 a=pow(abs(n0),4.);a/=a.x+a.y+a.z;
const float s=420.;
float3 dx=Texture2DSample(TD,TDSampler,P.yz/s).rgb,dy=Texture2DSample(TD,TDSampler,P.xz/s).rgb,dz=Texture2DSample(TD,TDSampler,P.xy/s).rgb;
float3 tex=dx*a.x+dy*a.y+dz*a.z;float lum=dot(tex,float3(.3,.55,.15));
float2 nx=Texture2DSample(TN,TNSampler,P.yz/s).rg*2-1,ny=Texture2DSample(TN,TNSampler,P.xz/s).rg*2-1,nz=Texture2DSample(TN,TNSampler,P.xy/s).rg*2-1;
float3 g=float3(0,nx.x,nx.y)*a.x*sign(n0.x)+float3(ny.x,0,ny.y)*a.y*sign(n0.y)+float3(nz.x,nz.y,0)*a.z;
float3 c;float rough=.88;
if(VA>.5)
{
    // strata: by height in the desert's frame, wobbling a little across the land, a palette of sandstones
    float zz=P.z+70.*(F.N(P.xy/1700.)-.5)+22.*(F.N(P.xy/260.)-.5);
    // (2026-12-16: the first bands read as candy stripes) formations ~9 m thick, each one sandstone, a neighbour's colour
    // bleeding across its contacts; within each, beds of uneven thickness that only shift its tone
    float zu=zz/880.;float unit=floor(zu);float hb=F.H(float2(unit,3.7)),hn=F.H(float2(unit+1.,3.7));
    float3 P0=float3(.55,.33,.18),P1=float3(.5,.27,.14),P2=float3(.58,.41,.26),P3=float3(.45,.25,.14);
    float3 pal=hb<.3?P0:hb<.55?P1:hb<.8?P2:P3;float3 nxt=hn<.3?P0:hn<.55?P1:hn<.8?P2:P3;
    pal=lerp(pal,nxt,smoothstep(.7,1.,frac(zu))*.5);
    float bz=zz/150.+.8*F.N(float2(zz/600.,P.x/2000.));float band=floor(bz);float fb=frac(bz);
    pal*=lerp(.9,1.08,F.H(float2(band,9.1)))*lerp(1.,.9,smoothstep(.85,1.,fb));   // the beds, a darker parting under each
    pal*=lerp(.94,1.05,F.N(float2(zz/13.,P.x/900.)));         // fine laminae
    c=pal*lerp(.55,1.25,saturate(lum/.35));
    // desert varnish: dark streaks down the steep faces, from the lip of a hard band
    float up=1.-abs(n0.z);float2 tg=normalize(float2(-n0.y,n0.x)+1e-4);
    float v=F.N(float2(dot(P.xy,tg)/55.,zz/700.))*.7+F.N(float2(dot(P.xy,tg)/14.,zz/240.))*.3;
    c*=lerp(1.,.42,smoothstep(.6,.82,v)*smoothstep(.55,.9,up)*(1.-smoothstep(.0,.25,fb)));
    // sand lying on what is flat enough to hold it
    float lie=smoothstep(.62,.86,n0.z+(F.N(P.xy/60.)-.5)*.25);
    c=lerp(c,float3(.5,.33,.17)*lerp(.95,1.05,F.N(P.xy/30.)),lie);g*=1.-lie*.8;rough=lerp(.86,.9,lie);
    c*=VC.rgb;
}
else
{
    // dressed stone: one pale sandstone, worn, the sand in its hollows
    c=VC.rgb*float3(.66,.53,.38)*lerp(.62,1.18,saturate(lum/.35))*lerp(.9,1.05,F.N(P.xy/40.+P.z/55.));
    float lie=smoothstep(.7,.9,n0.z);c=lerp(c,float3(.52,.35,.19),lie*.7);
}
Rough=rough;
WN=normalize(n0+g*.9);
return c;
'''


def rock(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m)
    c = custom(m, ROCK, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'VC': v, 'VA': (v, 'A'),
                         'TD': tobj(m, f'{GORGE}/T_cliff_side_diff_2k'), 'TN': tobj(m, f'{GORGE}/T_cliff_side_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .3), P.MP_SPECULAR)


# ---------------------------------------------------------------- the sky
SKY = NOISE + r'''
float3 d=-normalize(D);float el=d.z;float3 s=normalize(Sun.xyz);float ct=dot(d,s);
float3 zen=float3(.13,.3,.74),hor=float3(.95,.8,.62);
float3 c=lerp(hor,zen,pow(saturate(el),.42));
c=lerp(c,float3(.78,.62,.46),saturate(-el*6.));                            // below the horizon: the far dust
c+=float3(.55,.34,.16)*exp(-max(el,0.)*7.)*saturate(ct*.5+.5);            // the horizon warmer on the sun's side
c+=float3(1.3,.82,.45)*pow(saturate(ct),9.)*.9+float3(1.4,.9,.5)*pow(saturate(ct),90.)*2.2;
c+=float3(60.,48.,34.)*smoothstep(.99955,.9998,ct);                        // the sun
c+=float3(.03,.025,.02)*(F.B(float2(atan2(d.y,d.x)*30.,el*90.))-.5)*exp(-max(el,0.)*14.);   // a little grain in the haze
return c*Bright;
'''


def sky(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('is_sky', True)
    sun = node(m, unreal.MaterialExpressionVectorParameter, parameter_name='SunDir', default_value=unreal.LinearColor(-.89, -.37, .28, 0))
    out(custom(m, SKY, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'Sun': sun, 'Bright': scalar(m, 'Bright', 1.4)}), P.MP_EMISSIVE_COLOR)


# ---------------------------------------------------------------- made and grown things (slice 2)
PAINT = NOISE + r"""
float3 c=pow(max(VC.rgb,.0001),2.2);
float m=F.B(P.xy/37.+P.z/53.);c*=lerp(.88,1.08,m);
float weave=VA;
float2 q=P.xy+P.z*.7;float wv=(sin(q.x*1.9)*sin(q.y*1.9))*.5+.5;
c*=lerp(1.,lerp(.93,1.04,wv),weave);
Rough=lerp(.72,.9,weave);
return c;
"""


def paint(m):
    m.set_editor_property('two_sided', True)
    v = vc(m)
    c = custom(m, PAINT, {'VC': v, 'VA': (v, 'A'), 'P': wp(m)}, extra=[('Rough', F1)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(const(m, .3), P.MP_SPECULAR)


WATER = NOISE + r"""
float d=saturate(VA);
float3 deep=float3(.02,.12,.12),shal=float3(.32,.36,.26),edge=float3(.46,.34,.2);
float3 c=lerp(shal,deep,smoothstep(.05,.8,d));c=lerp(edge,c,smoothstep(0.,.12,d));
float2 p=P.xy;float t=Time;
float2 w=normalize(float2(.97,-.24));
float a=F.N(p/90.+w*t*.35)-.5,b=F.N(p/31.-w.yx*t*.6+4.)-.5,e=F.N(p/12.+w*t*1.1+9.)-.5;
float3 g=float3(a*.18+b*.12+e*.06,(b-a)*.14+e*.05,0);
WN=normalize(float3(0,0,1)-g*smoothstep(0.,.15,d));
Rough=lerp(.5,.04,smoothstep(0.,.15,d));
return c;
"""


def water(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m)
    c = custom(m, WATER, {'VA': (v, 'A'), 'P': wp(m), 'Time': node(m, unreal.MaterialExpressionTime)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .6), P.MP_SPECULAR)


for name, fn in (('M_DesertSand', sand), ('M_DesertRock', rock), ('M_DesertSky', sky), ('M_DesertPaint', paint), ('M_DesertWater', water)): material(name, fn)
unreal.log('CHUCK_DESERT_ASSETS done')
