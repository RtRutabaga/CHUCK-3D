"""The Collided Desert's materials, slice 1 (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding
CHUCK_DESERT_ONLY=M_DesertSand[,...] rebuilds only those. (2026-12-18, the look pass) CC0 Poly Haven photo sets fetched by
Tools/Fetch-DesertTextures.ps1 into SourceAssets/Props/Desert/Textures are imported to /Game/Art/Desert/Tex: aerial_beach_01 (the
sand's wind ripples), worn_rock_natural_01 (the cliffs' weathered sandstone), rock_face (desert varnish); the rock also keeps
Chult's cliff_side set (/Game/Art/ChultGorge) for its larger fractures. The sand's dust, grains, blown sheets and paw prints
(M_DesertDust, M_DesertGrain, M_DesertDrift, M_DesertPrint) are drawn by ADesertSandFx (DesertSand.cpp).

  M_DesertWindSand and M_DesertWeatheredRock are the surface pass variants for dune and mesa meshes.
  M_DesertSand   the original dunes. Wind ripples across the windward faces (crests across the wind, from the west a little north),
                 avalanche streaks down the slipfaces, heavier grains in the ripples' troughs; normals in world space.
                 (2026-12-23) ripple shadows in the low sun, quartz sparkle, and his trail read from RT_DesertTrail through
                 MPC_DesertSand (both made here; ADesertSandFx draws the trail and sets the collection).
  M_DesertRock   layered sandstone: its strata by height in the desert's own frame (so every butte's bands line up), desert varnish
                 streaking down the faces, sand lying on anything flat. Vertex alpha 0 is dressed stone (the ruins); RGB tints.
  M_DesertPaint  (slice 2) things made and grown: vertex RGB the albedo (sRGB), A the weave (1 hide and cloth: a fine woven grain
                 and a rougher face; 0 plain: wood, bone, leaves), a little world-space mottling; two-sided (leaves, tent walls).
  M_DesertWater  (slice 2) the oasis's pool: deep green-blue to a sandy shallow edge (vertex alpha the depth, 0 shore .. 1 deep),
                 slow wind ripples on its face, glossy.
  M_DesertCourt  (2026-12-22, E5; 12-23 a woodland castle's) mossy walls, dressed blocks, cobbles, slates, planks (vertex alpha).
  M_DesertWood   (2026-12-23, E5) the castle's woodland floor, the sand blown in at its edge (vertex alpha).
  M_DesertAstral (2026-12-25, E8) the Astral Sea far under the archipelago, out to the horizon: slow clouds of violet and blue, stars.
  M_DesertAstralSky (2026-12-25) that Sea all round, by direction: the flight home between worlds (DesertBlast.cpp).
M_DesertRift   (2026-12-25, E8) the trio's light: one card, a seam of light in a torn edge of the Astral. UV 0..1.
  M_DesertSky    unlit dome: a clear late-afternoon sky, deep blue overhead to a pale dusty horizon, warm round the low sun.
                 SunDir (toward the sun) set by ADesertSetting.
"""
import os
import unreal

DEST = '/Game/Art/Desert'; GORGE = '/Game/Art/ChultGorge'; TEXDIR = '/Game/Art/Desert/Tex'; FIRE = '/Game/Art/ChultTemple/Fire'
SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'SourceAssets', 'Props', 'Desert', 'Textures')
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


def camrel(m):   # the camera from the owner's origin
    s = node(m, unreal.MaterialExpressionSubtract); link(node(m, unreal.MaterialExpressionCameraPositionWS), s, 'A'); link(node(m, unreal.MaterialExpressionActorPositionWS), s, 'B'); return s


def photo(asset, role, folder=None):
    """(2026-12-18) A Poly Haven 2K photo map from SourceAssets/Props/Desert/Textures, imported once (CHUCK_DESERT_REIMPORT=1 again)."""
    name = f'T_{asset}_{role}'
    tex = unreal.load_asset(f'{TEXDIR}/{name}') if ASSETS.does_asset_exist(f'{TEXDIR}/{name}') else None
    if tex and not os.environ.get('CHUCK_DESERT_REIMPORT'): return tex
    ASSETS.make_directory(TEXDIR)
    task = unreal.AssetImportTask(); task.filename = os.path.join(folder or SRC, f'{asset}_{role}_2k.jpg'); task.destination_path = TEXDIR; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = unreal.load_asset(f'{TEXDIR}/{name}')
    if not tex: raise RuntimeError(f'{name}: import failed (run Tools/Fetch-DesertTextures.ps1 first)')
    tex.set_editor_property('srgb', role == 'diff')
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP if role == 'nor_dx' else unreal.TextureCompressionSettings.TC_DEFAULT)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); unreal.log(f'CHUCK_DESERT_TEXTURE {name}')
    return tex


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
# (2026-12-18, the user: "make desert look much better ... really stunning") the first sand's drawn ripples were huge, even
# and zebra-like from afar: now the CC0 beach-ripple photo's relief laid across the wind at two scales, warped and patchy,
# strongest close by and gone by ~35 m (the dunes' own shading takes over), the colour warmer and paler, finer grain
SAND = NOISE + r"""
float3 n0=normalize(Vn);float2 p=P.xy;float dist=length(P-Cam);
float mac=F.B(p/2600.),mid=F.B(p/340.+5.),fine=F.N(p/23.);
// (2026-12-20, "even more stunning") warmer and richer: the stills showed a pale, lilac-grey sand; now ochre to apricot, with
// drifts of deeper iron-red sand in the hollows and paler, sun-bleached windward backs
float3 c=lerp(float3(.66,.4,.19),float3(.78,.52,.27),mac);c*=lerp(.95,1.04,mid)*lerp(.98,1.02,fine);
float iron=smoothstep(.45,.8,F.B(p/1100.+9.))*.55;c=lerp(c,c*float3(.92,.72,.58),iron);
float steep=saturate((1.-n0.z)/.22);           // 0 on the flat and the windward backs, 1 on a slipface
float2 w=normalize(float2(.97,-.24));float2 wa=float2(-w.y,w.x);   // the wind, and along the crests
float lee=dot(n0.xy,w);                          // + the lee (downwind) faces, - the windward backs
c*=lerp(1.,lerp(1.05,.9,saturate(lee*4.+.5)),saturate(length(n0.xy)*6.));c=lerp(c,c*float3(1.04,.96,.9),saturate(lee*5.));
float2 q=float2(dot(p,wa),dot(p,w));
float2 warp=float2(F.N(p/700.),F.N(p/700.+3.7))*90.+float2(F.N(p/160.+1.),F.N(p/160.+8.))*14.;
#if CHUCK_WIND_SAND
// Wind combs shallow, curving ribbons through smoother patches of compact sand.
float swale=F.N(float2(q.x/920.,q.y/450.)+mid*.45);
warp.y+=55.*sin(q.x/270.+swale*2.)+65.*(swale-.5);
#endif
float2 u1=(q+warp)/330.,u2=(float2(q.x*.94+q.y*.34,q.y*.94-q.x*.34)+warp*1.6)/560.+float2(.37,.61);
float3 t1=Texture2DSample(RN,RNSampler,u1).rgb,t2=Texture2DSample(RN,RNSampler,u2).rgb;
float2 r1=t1.rg*2-1,r2=t2.rg*2-1;r1.y=-r1.y;r2.y=-r2.y;   // (DirectX normals)
float patch=smoothstep(.2,.75,F.N(p/520.+2.));             // the ripples come and go in patches, as the wind laid them
float near=1.-smoothstep(900.,3500.,dist);
float amp=lerp(.35,1.,patch)*near*(1.-smoothstep(.35,.85,steep));
float2 rg=lerp(r1,r2,.42)*amp*.85;
// (2026-12-24, DESERT-SAND-IDEAS 12, 13) from the vertices (white: plain sand): a brink (r), a wind tail (g), a hollow's gravel (b)
float crest=1.-VC.r,tail=1.-VC.g,lag=1.-VC.b;
#if CHUCK_WIND_SAND
float comb=smoothstep(.23,.7,swale*.62+patch*.38-.14*lee);
amp*=(.33+.67*comb);
// Rotate the second sample's relief back out of its texture frame.
float2 wide=float2(.94*r2.x-.34*r2.y,.34*r2.x+.94*r2.y);
rg=lerp(r1,wide,smoothstep(.23,.78,mid))*.88*amp;
// (12) the ripples turn with the ground: on a cross slope the grains fall downhill as they are blown, so the crests swing round it. Three
// fixed frames blended by the slope (a frame turned pixel by pixel would shear, so far from the origin). Finer and sharper at the brinks.
float turn=clamp(dot(n0.xy,wa)*4.2,-1.,1.);float2 gt=0;float2 pw=p+wa*warp.x+w*warp.y;
for(int k=-1;k<=1;k++)
{
    float wk=k==0?1.-abs(turn):saturate(turn*k);wk=smoothstep(.22,.78,wk);
    float ck=cos(k*.62),sk=sin(k*.62);float2 wi=w*ck+wa*sk,ai=wa*ck-w*sk;
    float2 rk=Texture2DSample(RN,RNSampler,float2(dot(pw,ai),dot(pw,wi))/330.+k*.29).rg*2-1;rk.y=-rk.y;
    gt+=wk*(ai*rk.x+wi*rk.y);
}
float2 rf=Texture2DSample(RN,RNSampler,(q+warp*.6)/165.+.17).rg*2-1;rf.y=-rf.y;
float2 gw=lerp(gt,wa*wide.x+w*wide.y,smoothstep(.3,.85,mid)*.6*(1.-abs(turn)));
gw=lerp(gw,(wa*rf.x+w*rf.y)*1.15,crest*.75)*.88*amp;
rg=float2(dot(gw,wa),dot(gw,w));
c*=lerp(float3(.91,.84,.78),float3(1.04,1.035,1.02),smoothstep(.18,.76,swale));
#endif
float3 g=float3(wa*rg.x+w*rg.y,0);
float d1=dot(Texture2DSample(RD,RDSampler,u1).rgb,float3(.3,.55,.15));
c*=lerp(1.,lerp(.9,1.08,saturate((d1-.35)*2.5+.5)),amp*.7);
#if CHUCK_SNOW
// (2026-12-23, E6) snow: the same wind's relief, softer; white, blue in its hollows, a crust polished here and there
c=lerp(float3(.66,.74,.86),float3(.8,.83,.88),saturate(.35+.5*mac+.35*(mid-.5)));c*=lerp(.97,1.02,fine);
g*=.32;amp*=.32;
#endif
// far off, the wind's broad sheets and the dunes' streaky colour (the ripples' place)
float sheet=F.N(float2(q.x/1400.,q.y/240.));c*=lerp(1.,lerp(.95,1.04,sheet),smoothstep(1500.,5000.,dist));
// slipface: avalanche tongues down the face. (2026-12-24: their frame turned pixel by pixel with the normal, which so far from the origin
// scrambled them into noise; now the two nearest of 18 fixed directions, blended) Each runs from under the brink, its edges raised a
// little, paler fresh sand in it, darker between
if(steep>.01)
{
    float fa=atan2(n0.y,n0.x)/.349066;float lo=floor(fa),fr=smoothstep(.3,.7,fa-lo);float tone=0;float2 rel=0;
    for(int k2=0;k2<2;k2++)
    {
        float an=(lo+k2)*.349066,wk2=k2?fr:1.-fr;float2 d2=float2(cos(an),sin(an)),a2=float2(-d2.y,d2.x);
        float s2=dot(p,a2)+16.*(F.N(p/190.+k2)-.5),l2=dot(p,d2);
        float h0=smoothstep(.36,.66,F.N(float2(s2/30.,l2/520.))),h1=smoothstep(.36,.66,F.N(float2((s2+4.)/30.,l2/520.)));
        float f0=F.N(float2(s2/8.,l2/140.)),f1=F.N(float2((s2+2.)/8.,l2/140.));
        tone+=wk2*(h0*.75+f0*.25);rel+=wk2*a2*((h1-h0)*.36+(f1-f0)*.15);
    }
    float fade=1.-smoothstep(1500.,6000.,dist);
    c=lerp(c,c*lerp(float3(.87,.85,.84),float3(1.1,1.08,1.04),tone),steep*lerp(.45,1.,fade));
    g+=float3(rel*steep*fade,0);
}
#if !CHUCK_SNOW
// (13) colour by place: brinks bleached, tails of fresh pale sand, dark lag gravel where the wind has scoured a hollow down to it
c=lerp(c,c*float3(1.1,1.09,1.07),saturate(crest*.8+tail*.75));
float grit=lag*smoothstep(.36,.56,F.B(p/260.+11.));
if(grit>.01)
{
    float2 gc=floor(p/2.6),gc2=floor(p/6.5+.5);float s1=step(.6,F.H(gc)),s3=step(.8,F.H(gc2+4.7));
    float nr=1.-smoothstep(300.,1400.,dist);float cov=lerp(.42,saturate(s1*.75+s3),nr);
    c=lerp(c,c*lerp(float3(.5,.47,.46),float3(.74,.66,.6),F.H(gc2+1.3)),cov*grit*.85);
    g*=1.-.7*grit;amp*=1.-.8*grit;g+=float3((F.H(gc+2.)-.5),(F.H(gc+5.)-.5),0)*.5*nr*grit*s1;
}
#endif
// (2026-12-23, DESERT-SAND-IDEAS 11) ripple shadows at grazing light: the low sun (DesertSetting.cpp's SunRot) throws each ripple's
// lee into a hairline shadow, so the ripples band light and dark the way they do in a real late afternoon
float3 Ls=normalize(float3(-.868,-.36,.342));
float3 rn=normalize(n0-g);float lit0=dot(n0,Ls),lit1=dot(rn,Ls);
float rsh=lerp(1.,.62,smoothstep(.0,.1,lit0*.55-lit1)*amp*saturate(lit0*4.));   // (applied after the trail, which smooths it away)
// (2026-12-23, idea 2) his trail: RT_DesertTrail over a window round him (MPC_DesertSand's Trail: centre, size, on), R pressed in,
// G the scar of sand that slid; a groove (its walls bend the light), a darker disturbed floor, a paler lip; ripples wiped from it
float rough0=lerp(.92,.84,patch*near);float spec=.35;
float trS=max(TC.z,1.);float2 dc=abs(P.xy-TC.xy);
float inb=TC.w*(1.-smoothstep(trS*.38,trS*.47,max(dc.x,dc.y)))*(1.-smoothstep(2500.,4500.,dist));
if(inb>.001)
{
    float2 tu=P.xy/trS;float tx=1.5/2048.,off=1.5*trS/2048.;
    float2 s0=Texture2DSample(TR,TRSampler,tu).rg;
    float hx1=saturate(Texture2DSample(TR,TRSampler,tu+float2(tx,0)).r),hx0=saturate(Texture2DSample(TR,TRSampler,tu-float2(tx,0)).r);
    float hy1=saturate(Texture2DSample(TR,TRSampler,tu+float2(0,tx)).r),hy0=saturate(Texture2DSample(TR,TRSampler,tu-float2(0,tx)).r);
    float wide=(saturate(Texture2DSample(TR,TRSampler,tu+float2(2.2*tx,2.2*tx)).r)+saturate(Texture2DSample(TR,TRSampler,tu-float2(2.2*tx,2.2*tx)).r)
               +saturate(Texture2DSample(TR,TRSampler,tu+float2(2.2*tx,-2.2*tx)).r)+saturate(Texture2DSample(TR,TRSampler,tu-float2(2.2*tx,-2.2*tx)).r))*.25;
    float d=saturate(s0.r)*inb,scar=saturate(s0.g)*inb,rim=saturate(wide-saturate(s0.r))*inb;
    g*=1.-saturate(d*1.6+scar*.8);
    g+=float3(-(hx1-hx0),-(hy1-hy0),0)*(3./(2.*off))*inb;   // (the groove 3 cm deep at full press)
#if CHUCK_SNOW
    c*=lerp(float3(1,1,1),float3(.6,.7,.84),d)*(1.+.06*rim);
#else
    c*=lerp(1.,.7,d)*(1.+.16*rim)*lerp(1.,.84,scar);
#endif
      // (first pass .8/.09 hardly read at his camera's distance)
    rough0=lerp(rough0,.95,d);
    rsh=lerp(rsh,1.,saturate(d*1.6+scar));   // (no ripples in the trodden floor: the first pass's trail was lost among their shadows)
}
c*=rsh;
// (idea 10) sparkle: quartz grains catching the low sun, a different few as the eye moves; real specular, so none in shadow. Cells
// grow with distance in steps of two, so they stay about a pixel
float cs=.22*exp2(floor(log2(max(1.,dist/260.))));float2 cell=floor(p/cs);
float3 Vv=normalize(Cam-P);float3 hv=normalize(Ls+Vv);
float pick=F.H(cell+floor(Vv.xy*14.)*7.31);
#if CHUCK_SNOW
cs*=.5;cell=floor(p/cs);pick=F.H(cell+floor(Vv.xy*14.)*7.31);
#endif
float sp=step(.985,pick)*(1.-smoothstep(400.,2600.,dist))*saturate(lit0*5.)*saturate(dot(n0,hv)*2.)*smoothstep(.3,.5,abs(normalize(cross(ddx(P),ddy(P))).z));   // (2026-12-30: not down a skirt, lit as its ground)
float3 fn=normalize(hv+float3(F.H(cell+3.1)-.5,F.H(cell+9.7)-.5,0)*.08);
Rough=lerp(rough0,.12,sp);
Spec=lerp(spec,1.,sp);
WN=normalize(lerp(normalize(n0-g),fn,sp));
return c;
"""


def sand_collection():
    """(2026-12-23) MPC_DesertSand: Trail = (centre x, y desert-local cm, window cm, on 0/1), set by ADesertSandFx."""
    path = f'{DEST}/MPC_DesertSand'
    mpc = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset('MPC_DesertSand', DEST, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    if [str(x.get_editor_property('parameter_name')) for x in mpc.get_editor_property('vector_parameters')] != ['Trail']:
        x = unreal.CollectionVectorParameter(); x.set_editor_property('parameter_name', 'Trail'); x.set_editor_property('default_value', unreal.LinearColor(0, 0, 6144., 0))
        mpc.set_editor_property('vector_parameters', [x])
    ASSETS.save_loaded_asset(mpc, only_if_is_dirty=False); return mpc


def trail_target():
    """(2026-12-23) RT_DesertTrail: 2048 square, two half floats (R pressed, G scar), wrapped; drawn into at runtime."""
    path = f'{DEST}/RT_DesertTrail'
    rt = unreal.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset('RT_DesertTrail', DEST, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
    rt.set_editor_property('size_x', 2048); rt.set_editor_property('size_y', 2048)
    rt.set_editor_property('render_target_format', unreal.TextureRenderTargetFormat.RTF_RG16F)
    rt.set_editor_property('clear_color', unreal.LinearColor(0, 0, 0, 1))
    rt.set_editor_property('address_x', unreal.TextureAddress.TA_WRAP); rt.set_editor_property('address_y', unreal.TextureAddress.TA_WRAP)
    ASSETS.save_loaded_asset(rt, only_if_is_dirty=False); return rt


def sand(m, wind=False, snow=False):
    m.set_editor_property('tangent_space_normal', False)
    code = f'#define CHUCK_WIND_SAND {int(wind)}\n#define CHUCK_SNOW {int(snow)}\n' + SAND + '\n#undef CHUCK_WIND_SAND\n#undef CHUCK_SNOW\n'
    c = custom(m, code, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VC': vc(m),
                         'RN': tobj(m, f'{TEXDIR}/T_aerial_beach_01_nor_dx', ST.SAMPLERTYPE_NORMAL), 'RD': tobj(m, f'{TEXDIR}/T_aerial_beach_01_diff'),
                         'TR': node(m, unreal.MaterialExpressionTextureObject, texture=trail_target(), sampler_type=ST.SAMPLERTYPE_LINEAR_COLOR),
                         'TC': node(m, unreal.MaterialExpressionCollectionParameter, collection=sand_collection(), parameter_name='Trail')},
               extra=[('Rough', F1), ('WN', F3), ('Spec', F1)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(c, P.MP_SPECULAR, 'Spec')


# ---------------------------------------------------------------- the rock
# (2026-12-18, the look pass: "better looking cliffs") weathered sandstone photographed (worn_rock_natural_01) for the faces'
# grain and relief, close and far; Chult's cliff_side for the larger fractures; rock_face's dark streaks for the desert varnish
# hanging down the walls; formations in reds, rusts and creams rather than one orange; the beds' partings deeper
ROCK = NOISE + r"""
float3 n0=normalize(Vn);float3 a=pow(abs(n0),4.);a/=a.x+a.y+a.z;float dist=length(P-Cam);
#define TRI(T,s) (Texture2DSample(T,T##Sampler,P.yz/(s)).rgb*a.x+Texture2DSample(T,T##Sampler,P.xz/(s)).rgb*a.y+Texture2DSample(T,T##Sampler,P.xy/(s)).rgb*a.z)
float3 tex=TRI(TD,360.);float lum=dot(tex,float3(.3,.55,.15));
float lumF=dot(TRI(TD,1500.),float3(.3,.55,.15));   // the same grain four times larger, for the far faces
float2 nx=Texture2DSample(TN,TNSampler,P.yz/360.).rg*2-1,ny=Texture2DSample(TN,TNSampler,P.xz/360.).rg*2-1,nz=Texture2DSample(TN,TNSampler,P.xy/360.).rg*2-1;
float2 mx=Texture2DSample(CN,CNSampler,P.yz/950.).rg*2-1,my=Texture2DSample(CN,CNSampler,P.xz/950.).rg*2-1,mz=Texture2DSample(CN,CNSampler,P.xy/950.).rg*2-1;
nx.y=-nx.y;ny.y=-ny.y;nz.y=-nz.y;mx.y=-mx.y;my.y=-my.y;mz.y=-mz.y;   // (DirectX normals)
float near=1.-smoothstep(2500.,9000.,dist);
float2 bx=nx*near+mx*.8,by=ny*near+my*.8,bz=nz*near+mz*.8;
float3 g=float3(0,bx.x,bx.y)*a.x*sign(n0.x)+float3(by.x,0,by.y)*a.y*sign(n0.y)+float3(bz.x,bz.y,0)*a.z;
float l=lerp(lumF,lum,near);
float3 c;float rough=.88;
if(VA>.5)
{
    // strata: by height in the desert's frame, wobbling a little across the land
    float zz=P.z+70.*(F.N(P.xy/1700.)-.5)+22.*(F.N(P.xy/260.)-.5);
#if CHUCK_WEATHERED_ROCK
    // Long tilted beds shared by neighbouring faces, with finer undulation in soft layers.
    zz+=180.*(F.N(P.xy/3100.+4.)-.5)+42.*sin(P.x/520.+P.y/830.+P.z/700.);
#endif
    // formations ~9 m thick, each its own sandstone, a neighbour's colour bleeding across its contacts; within each, beds of uneven
    // thickness that only shift its tone, a dark recessed parting under each
    float zu=zz/880.;float unit=floor(zu);float hb=F.H(float2(unit,3.7)),hn=F.H(float2(unit+1.,3.7));
    float3 P0=float3(.6,.34,.19),P1=float3(.52,.27,.15),P2=float3(.72,.53,.35),P3=float3(.45,.24,.14);
    float3 pal=hb<.32?P0:hb<.55?P1:hb<.78?P2:P3;float3 nxt=hn<.32?P0:hn<.55?P1:hn<.78?P2:P3;
    pal=lerp(pal,nxt,smoothstep(.72,1.,frac(zu))*.5);
    float bz2=zz/150.+.8*F.N(float2(zz/600.,P.x/2000.));
#if CHUCK_WEATHERED_ROCK
    bz2+=.62*F.N(float2(zz/260.,(P.x+P.y)/1350.));
#endif
    float band=floor(bz2);float fb=frac(bz2);
    pal*=lerp(.88,1.08,F.H(float2(band,9.1)))*lerp(1.,.72,smoothstep(.88,1.,fb));
    pal*=lerp(.94,1.05,F.N(float2(zz/13.,P.x/900.)));
    c=pal*lerp(.5,1.3,saturate((l-.2)/.42));
    // desert varnish: dark streaks hanging down the steep faces from the lip of a hard band (the photo's own dark streaks, stretched)
    float up=1.-abs(n0.z);float2 tg=normalize(float2(-n0.y,n0.x)+1e-4);
    float vr=dot(Texture2DSample(VD,VDSampler,float2(dot(P.xy,tg)/700.,zz/2600.)).rgb,float3(.3,.55,.15));
    float v=F.N(float2(dot(P.xy,tg)/55.,zz/700.))*.6+F.N(float2(dot(P.xy,tg)/14.,zz/240.))*.25+(.35-vr)*.6;
    c*=lerp(1.,.45,smoothstep(.5,.78,v)*smoothstep(.55,.9,up)*(1.-smoothstep(.0,.25,fb)));
    // (2026-12-20) runnels: rain-cut grooves down the steep faces, a few metres apart, wandering; shadowed in their hollows and
    // bending the light across the face, so even the far, coarse mesas read as worn stone rather than smooth loaves
    float ru=dot(P.xy,tg)/(65.+40.*F.N(P.xy/3000.));float rw=ru+1.6*F.N(float2(ru*.2,zz/900.));
    float run=pow(abs(sin(rw*3.1416)),3.)*smoothstep(.55,.9,up)*(.55+.45*F.N(float2(ru*.3,zz/400.)));
    c*=lerp(1.,.74,run*(1.-smoothstep(.0,.15,fb)*.5));
    g+=float3(tg*cos(rw*3.1416)*sign(sin(rw*3.1416))*run*.55,0);
    // pale sand-blasted lower faces, and sand lying on what is flat enough to hold it
#if CHUCK_WEATHERED_ROCK
    // Patchy mineral seams and weathering that follows the exposed bedding.
    float wear=F.N(P.xy/480.+zz/760.);
    float chalk=smoothstep(.56,.82,wear)*(1.-smoothstep(.018,.075,abs(fb-.8)));
    c=lerp(c,float3(.82,.63,.43),.32*chalk);
    float cavity=smoothstep(.52,.79,up)*smoothstep(.34,.76,wear)*(1.-smoothstep(.14,.38,fb));
    c*=1.-.29*cavity;
    g.z+=.32*cavity;
    float lie=smoothstep(.64,.98,n0.z+(F.N(P.xy/60.)-.5)*.22)*(.34+.56*wear);
#else
    float lie=smoothstep(.62,.86,n0.z+(F.N(P.xy/60.)-.5)*.25);
#endif
    c=lerp(c,float3(.62,.42,.24)*lerp(.95,1.05,F.N(P.xy/30.)),lie);g*=1.-lie*.8;rough=lerp(.86,.92,lie);
    c*=VC.rgb;
}
else
{
    // dressed stone: one pale sandstone, worn, the sand in its hollows
    c=VC.rgb*float3(.7,.56,.4)*lerp(.6,1.2,saturate((l-.2)/.42))*lerp(.9,1.05,F.N(P.xy/40.+P.z/55.));
    float lie=smoothstep(.7,.9,n0.z);c=lerp(c,float3(.6,.41,.23),lie*.7);
}
Rough=rough;
WN=normalize(n0+g*.85);
return c;
"""


def rock(m, weathered=False):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m)
    code = f'#define CHUCK_WEATHERED_ROCK {int(weathered)}\n' + ROCK + '\n#undef CHUCK_WEATHERED_ROCK\n'
    c = custom(m, code, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VC': v, 'VA': (v, 'A'),
                         'TD': tobj(m, f'{TEXDIR}/T_worn_rock_natural_01_diff'), 'TN': tobj(m, f'{TEXDIR}/T_worn_rock_natural_01_nor_dx', ST.SAMPLERTYPE_NORMAL),
                         'CN': tobj(m, f'{GORGE}/T_cliff_side_nor_dx_2k', ST.SAMPLERTYPE_NORMAL), 'VD': tobj(m, f'{TEXDIR}/T_rock_face_diff')},
               extra=[('Rough', F1), ('WN', F3)])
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


# (2026-12-23, the user: "they should look like banners with the symbol of a sword on them") the knights' banner: crimson cloth, a gold
# border and a flat gold sword dyed into the weave (DesertEast5.cpp's SwordBanner gives UV in cm from the guard and the banner's size in
# the vertex colour's raw bytes). One tone, no relief of its own: the cloth's folds shade it like the field round it.
BANNER = NOISE + r"""
struct Sd
{
    float Box(float2 p,float2 h){float2 d=abs(p)-h;return length(max(d,0))+min(max(d.x,d.y),0);}
    float Sword(float2 p)
    {
        float a=abs(p.x);
        float w=lerp(8.,6.4,saturate(p.y/120.))*saturate((150.-p.y)/30.);           // the blade, tapering to its point
        float d=max(max(a-w,-p.y),p.y-150.);
        float gy=2.+7.*pow(saturate(a/34.),2.);                                     // the guard, its ends turned up and flared
        d=min(d,max(abs(p.y-gy)-lerp(4.,5.6,saturate(a/34.)),a-34.));
        d=min(d,Box(p-float2(0,-20.),float2(3.6,19.)));                             // the grip
        d=min(d,length(p-float2(0,-45.))-8.5);                                      // the pommel
        d=max(d,-max(a-1.1,max(14.-p.y,p.y-112.)));                                 // lines left in the field's red: the fuller,
        float rib=max(abs(frac((p.y+36.)/8.)-.5)*8.-1.,max(p.y+6.,-36.-p.y));       // the grip's binding
        return max(d,-rib);
    }
};
Sd G;
float4 b=round(VC*255.);float K=max(b.a,1.)/100.;float wide=b.r,drop=b.g*4.,guard=b.b*4.;
float2 cm=float2(UV.x*K,guard-UV.y*K);                                              // from the middle, down from the top
float edge=min(wide*.5-abs(cm.x),min(cm.y,drop-cm.y));
float wob=(F.N(cm/2.3)-.5)*.5;                                                      // dye bleeds a little along the threads
float d=G.Sword(UV)*K+wob,aa=max(fwidth(cm.x)+fwidth(cm.y),.25);
float gold=1.-smoothstep(-aa,aa,d);
float bord=smoothstep(3.-aa,3.+aa,edge+wob)*(1.-smoothstep(9.-aa,9.+aa,edge+wob));
gold=max(gold,bord);
float3 red=float3(.235,.012,.014),au=float3(.47,.27,.055);
float3 c=lerp(red,au,gold);
float near=1.-smoothstep(250.,900.,length(P-Cam));
float wv=sin(cm.x*8.)*sin(cm.y*8.)*.5+.5;c*=lerp(1.,lerp(.8,1.1,wv),near);           // the weave runs through field and gold alike
c*=lerp(.72,1.08,F.B(cm/47.+wide))*lerp(1.,.6,saturate(1.-(drop-cm.y)/70.)*F.N(cm/13.));   // faded and stained, most at the hem
return c;
"""


def banner(m):
    m.set_editor_property('two_sided', True); v = vc(m)
    v4 = node(m, unreal.MaterialExpressionAppendVector); link(v, v4, 'A'); link(v, v4, 'B', 'A')
    c = custom(m, BANNER, {'VC': v4, 'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'P': wp(m), 'Cam': camrel(m)})
    out(c, P.MP_BASE_COLOR); out(const(m, .93), P.MP_ROUGHNESS); out(const(m, .15), P.MP_SPECULAR)


# (2026-12-18) the oasis's turf: it was flat painted green. Now the Chult gorge's CC0 aerial grass-and-rock photo (Poly Haven
# aerial_grass_rock), at two scales, its greens dulled toward the oasis's own olive, giving out to dry patches and sand at its
# edges (the vertex colour's lushness: green over red), with the photo's own relief.
TURF = NOISE + r"""
float lush=saturate((VC.g-VC.r)*4.+.35);
float2 u1=P.xy/420.,u2=P.xy/1500.+.37;
float3 a=Texture2DSample(GD,GDSampler,u1).rgb,b=Texture2DSample(GD,GDSampler,u2).rgb;
float3 g=lerp(a,b,.35);float l=dot(g,float3(.3,.55,.15));
float3 grass=lerp(float3(l,l,l),g,.75)*float3(.86,1.,.72)*1.15;
float dry=smoothstep(.45,.75,F.N(P.xy/260.)+.35*(1.-lush));
float3 straw=float3(.42,.36,.22)*lerp(.75,1.15,l*2.);
float3 c=lerp(grass,straw,dry*.8);
c=lerp(float3(.6,.43,.27)*lerp(.85,1.05,F.N(P.xy/40.)),c,smoothstep(.1,.6,lush));
float2 n=Texture2DSample(GN,GNSampler,u1).rg*2-1;
WN=normalize(float3(n*.9,1));
Rough=.9;
return c;
"""


def turf(m):
    v = vc(m)
    c = custom(m, TURF, {'VC': v, 'P': wp(m), 'GD': tobj(m, '/Game/Art/ChultGorge/T_aerial_grass_rock_diff_2k'),
                         'GN': tobj(m, '/Game/Art/ChultGorge/T_aerial_grass_rock_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .25), P.MP_SPECULAR)


WATER = NOISE + r"""
// (2026-12-19, the user: the oasis "more stunning") clear spring water: the sand bed seen through the shallows, turquoise as it
// deepens, deep teal in the middle; caustics wandering over the shallow bed, a pale wet line at the edge, fine wind ripples and
// a glassy face that holds the sky and the sun's glints
float d=saturate(VA);
float2 p=P.xy;float t=Time;
float2 w=normalize(float2(.97,-.24));
float3 bed=float3(.5,.43,.29),shal=float3(.09,.46,.44),mid=float3(.03,.3,.33),deep=float3(.01,.11,.16);
float3 c=lerp(bed*float3(.78,.92,.86),shal,smoothstep(.0,.3,d));c=lerp(c,mid,smoothstep(.3,.65,d));c=lerp(c,deep,smoothstep(.6,1.,d));
float k1=1.-abs(F.N(p/26.+float2(t*.21,t*.13))-.5)*2.,k2=1.-abs(F.N(p/19.-float2(t*.17,-t*.19)+5.)-.5)*2.;
float caus=pow(saturate(k1),9.)+pow(saturate(k2),9.);
c+=float3(.3,.34,.24)*caus*(1.-smoothstep(.15,.6,d))*.55;
float wet=1.-smoothstep(0.,.07,d);c=lerp(c,float3(.62,.6,.52),wet*.45*(.55+.45*F.N(p/7.+t*.3)));
float a=F.N(p/90.+w*t*.35)-.5,b=F.N(p/31.-w.yx*t*.6+4.)-.5,e=F.N(p/11.+w*t*1.3+9.)-.5,f=F.N(p/5.+w*t*2.2+2.)-.5;
float3 g=float3(a*.07+b*.05+e*.03+f*.012,(b-a)*.055+e*.022+f*.01,0);
WN=normalize(float3(0,0,1)-g*smoothstep(0.,.15,d));
Rough=lerp(.45,.07,smoothstep(0.,.12,d));
return c;
"""


def water(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m)
    c = custom(m, WATER, {'VA': (v, 'A'), 'P': wp(m), 'Time': node(m, unreal.MaterialExpressionTime)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .3), P.MP_SPECULAR)




# ---------------------------------------------------------------- (2026-12-18) the sand in motion (ADesertSandFx, DesertSand.cpp)
# Instanced camera-facing quads with six per-instance floats (frame, unused, opacity, red, green, blue): the colour is the sand's
# as lit (unlit sprites), set in C++.
DUST = r"""
float n=64.;float f=fmod(max(Frame,0.),n),f0=floor(f),b=f-f0,f1=fmod(f0+1.,n);
float2 c0=float2(fmod(f0,8.),floor(f0/8.)),c1=float2(fmod(f1,8.),floor(f1/8.));float2 uv=saturate(UV);
float4 s=lerp(Texture2DSample(Tex,TexSampler,(uv+c0)/8.),Texture2DSample(Tex,TexSampler,(uv+c1)/8.),b);
float fade=saturate(Opacity)*Soft*saturate((Depth-20.)/60.);
float3 col=float3(R,G,B)*(.8+.35*s.r);
return float4(col,s.a*fade);
"""
GRAIN = r"""
float r=length(UV-.5)*2.;
return float4(float3(R,G,B),smoothstep(1.,.35,r)*saturate(Opacity)*saturate((Depth-10.)/30.));
"""
DRIFT = NOISE + r"""
// a low sheet of sand blown along the wind: streaky, thickest low and in its middle, its streaks running along it
float2 uv=saturate(UV);
float env=smoothstep(0.,.3,uv.x)*smoothstep(1.,.55,uv.x)*exp(-pow((uv.y-.55)/.24,2.));
float s=F.N(float2(uv.x*5.-Frame*1.3,uv.y*16.))*F.N(float2(uv.x*2.2-Frame*.6+3.,uv.y*7.));
float a=env*smoothstep(.12,.55,s)*saturate(Opacity)*Soft*saturate((Depth-30.)/90.);
return float4(float3(R,G,B)*(.9+.3*s),a);
"""


def sprite(m, code, soft=None, tex=None):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('two_sided', True)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    data = [node(m, unreal.MaterialExpressionPerInstanceCustomData, data_index=i) for i in range(6)]
    ins = {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'Frame': data[0], 'Opacity': data[2], 'R': data[3], 'G': data[4], 'B': data[5],
           'Depth': node(m, unreal.MaterialExpressionPixelDepth)}
    if soft: ins['Soft'] = node(m, unreal.MaterialExpressionDepthFade, fade_distance_default=soft)
    if tex: ins['Tex'] = node(m, unreal.MaterialExpressionTextureObject, texture=tex)
    c = custom(m, code, ins, kind=unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    rgb = node(m, unreal.MaterialExpressionComponentMask, r=True, g=True, b=True, a=False); link(c, rgb, '')
    al = node(m, unreal.MaterialExpressionComponentMask, r=False, g=False, b=False, a=True); link(c, al, '')
    out(rgb, P.MP_EMISSIVE_COLOR); out(al, P.MP_OPACITY)


def dust(m):
    smoke = unreal.load_asset(f'{FIRE}/T_JetSmoke')
    if not smoke: raise RuntimeError('T_JetSmoke missing: run Tools/import_temple_fire.py first')
    sprite(m, DUST, 30., smoke)


def grain(m): sprite(m, GRAIN)
def drift(m): sprite(m, DRIFT, 40.)


# a paw print pressed into the sand (a deferred decal laid along his heading: U across, V heel to toe), fading with its life
PRINT = r"""
float2 uv=UV;
#define HT(q) (-(1.-smoothstep(.55,1.,length(((q)-float2(.5,.6))/float2(.2,.3))))*1.+.35*smoothstep(.85,1.,length(((q)-float2(.5,.6))/float2(.2,.3)))*(1.-smoothstep(1.,1.4,length(((q)-float2(.5,.6))/float2(.2,.3))))-.8*(1.-smoothstep(.4,1.,length(((q)-float2(.3,.2))/.075)))-.8*(1.-smoothstep(.4,1.,length(((q)-float2(.44,.14))/.075)))-.8*(1.-smoothstep(.4,1.,length(((q)-float2(.58,.14))/.075)))-.8*(1.-smoothstep(.4,1.,length(((q)-float2(.71,.2))/.075))))
float h=HT(uv);float e=.012;
float hu=HT(uv+float2(e,0.)),hv=HT(uv+float2(0.,e));
float3 nn=normalize(float3(-(hu-h)/e*.012,-(hv-h)/e*.012,1.));
WN=nn;
float dep=saturate(-h*1.4),rim=saturate(h*2.5);
Op=saturate(dep*1.3+rim)*Life;
Rough=.92;
return lerp(float3(.6,.4,.23),float3(.5,.32,.18),dep)*lerp(1.,1.06,rim);
"""


def footprint(m):
    m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    c = custom(m, PRINT, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'Life': node(m, unreal.MaterialExpressionDecalLifetimeOpacity)},
               extra=[('WN', F3), ('Op', F1), ('Rough', F1)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_NORMAL, 'WN'); out(c, P.MP_OPACITY, 'Op'); out(c, P.MP_ROUGHNESS, 'Rough')


# ---------------------------------------------------------------- (2026-12-22) E5, the courtyard of a world he never visited
# (2026-12-23, the user: "make it look more like this was a woodland castle area fused here with castle stone with some moss") One
# material for the castle's stone and the ship's deck, picked by vertex alpha, each a CC0 Poly Haven photo laid on the face it is
# on at its real size (Tools/Fetch-CastleTextures.ps1): 0 grey rubble walls (stone_wall_04, 1.7 m), 64 large dressed blocks
# (medieval_blocks_03, 2 m), 128 the yard's cobbles with moss in their joints (mossy_cobblestone, 2 m) giving way to turf in drifts
# (forrest_ground_01), 190 slates (grey_roof_tiles_02, 1.5 m), 232 planks (weathered_brown_planks). Moss grows over the stone:
# on what faces up, up from the ground, down from the tops in runs, and first in the joints. RGB tints. Normals in world space.
COURT = NOISE + r"""
float3 n0=normalize(Vn);float3 c;float rough=.85;float3 g=0;
float near=1.-smoothstep(2500.,9000.,length(P-Cam));
float2 q;float3 tu,tv;float flat_=step(.82,abs(n0.z));
if(flat_>.5){q=P.xy;tu=float3(1,0,0);tv=float3(0,1,0);}
else{float k=1./max(sqrt(saturate(1.-n0.z*n0.z)),.3);tv=float3(0,0,-1);
 if(abs(n0.x)>abs(n0.y)){q=float2(P.y,-P.z*k);tu=float3(0,1,0);}else{q=float2(P.x,-P.z*k);tu=float3(1,0,0);}}
float big=F.B(q/520.+3.),mid=F.N(q/95.),fine=F.N(q/5.5)*.6+F.N(q/2.1)*.4;
float moss=0.;
if(VA<.6)
{
    float2 uv;float3 d;float2 nm;
    if(VA<.12){uv=q/170.;d=Texture2DSample(BD,BDSampler,uv).rgb*float3(.98,1.03,1.08)*1.22;nm=Texture2DSample(BN,BNSampler,uv).rg*2-1;}
    else if(VA<.38){uv=q/200.;d=Texture2DSample(LD,LDSampler,uv).rgb;d=lerp(dot(d,float3(.3,.55,.15)).xxx,d,.5)*float3(.98,1.02,1.06)*1.18;nm=Texture2DSample(LN,LNSampler,uv).rg*2-1;}
    else{uv=q/200.;d=Texture2DSample(SD,SDSampler,uv).rgb*float3(.92,1.,.98);nm=Texture2DSample(SN,SNSampler,uv).rg*2-1;}
    float l=dot(d,float3(.3,.55,.15));
    c=d*lerp(.78,1.12,big)*lerp(.92,1.06,mid);                                    // no two metres of it alike
    float joint=1.-smoothstep(.06,.2,l);
    if(VA<.38)
    {
        float low=1.-smoothstep(20.,420.,P.z-Ground),up=smoothstep(.6,.95,n0.z);
        float run=F.N(float2(q.x/34.,q.y/640.+big*2.))*F.N(float2(q.x/120.+7.,q.y/900.));  // damp runs down the faces
        c*=lerp(1.,.62,saturate(run*1.7-.35)*(1.-up));
        moss=smoothstep(.54,.78,big*.62+mid*.2+low*.17+up*.1+joint*.2+run*.24-.06);
    }
    else
    {
        float turf=smoothstep(.5,.64,F.N(P.xy/420.+float2(5.,0.))*.8+mid*.2+fine*.05);  // (the yard's grass stands where this lies: DesertCastle.cpp)
        float3 t=Texture2DSample(GD,GDSampler,P.xy/200.).rgb*float3(.55,.72,.4);float2 tn=Texture2DSample(GN,GNSampler,P.xy/200.).rg*2-1;
        c=lerp(c,t,turf);nm=lerp(nm,tn,turf);
        moss=smoothstep(.52,.8,big*.7+joint*.45)*(1.-turf)*.7;
    }
    g=(tu*nm.x+tv*nm.y)*.95*near;
    float3 mc=lerp(float3(.022,.032,.011),float3(.07,.086,.028),saturate(fine*.8+mid*.35))*lerp(.8,1.15,big);
    float cover=saturate(moss*(.4+.7*fine));
    c=lerp(c,mc,cover);g*=1.-.55*cover;
    float2 e=float2(1.3,0);float h0=F.N(q/5.5);g-=(tu*(F.N((q+e.xy)/5.5)-h0)+tv*(F.N((q+e.yx)/5.5)-h0))*.6*cover*near;   // its pile
    rough=lerp(lerp(.8,.93,joint),.97,cover);
}
else if(VA<.82)
{
    float2 uv=q/150.;float3 d=Texture2DSample(TD,TDSampler,uv).rgb;float2 nm=Texture2DSample(TN,TNSampler,uv).rg*2-1;
    c=d*float3(.8,.88,1.)*lerp(.62,1.05,big);g=(tu*nm.x+tv*nm.y)*.9*near;rough=.62;
    moss=smoothstep(.56,.76,big*.75+mid*.25+fine*.06);c=lerp(c,lerp(float3(.03,.04,.014),float3(.08,.095,.032),fine),moss*.7);rough=lerp(rough,.95,moss);
}
else
{
    float2 uv=(flat_>.5?q:q.yx)/260.;                                             // planks along X on the flat, upright on a face
    float3 d=Texture2DSample(WD,WDSampler,uv).rgb;c=d*float3(1.02,.95,.86)*1.08;
    float2 nw=Texture2DSample(WNM,WNMSampler,uv).rg*2-1;if(flat_<.5)nw=nw.yx;
    g=(tu*nw.x+tv*nw.y)*.7*near;
}
c*=VC.rgb;
Rough=rough;
WN=normalize(n0+g);
return c;
"""

# (2026-12-23) the bark of the wood round the castle: the forest bark photo (tree_bark_03) in the tree's own frame, dull moss in
# patches low on it and on its limbs' tops
WOODBARK = NOISE + r"""
float3 w=pow(abs(normalize(LN)),5.);w/=dot(w,1);float S=150.;
float3 c=Texture2DSample(D,DSampler,P.yz/S).rgb*w.x+Texture2DSample(D,DSampler,P.xz/S).rgb*w.y+Texture2DSample(D,DSampler,P.xy/S).rgb*w.z;
float2 nx=Texture2DSample(NM,NMSampler,P.yz/S).rg*2-1,ny=Texture2DSample(NM,NMSampler,P.xz/S).rg*2-1,nz=Texture2DSample(NM,NMSampler,P.xy/S).rg*2-1;
float3 dn=float3(0,nx.x,nx.y)*w.x+float3(ny.x,0,ny.y)*w.y+float3(nz.x,nz.y,0)*w.z;
float2 q=float2(P.x+P.y,P.z);float big=F.B(q/110.),fine=F.N(q/4.)*.6+F.N(q/1.6)*.4;
float moss=smoothstep(.52,.78,big*.7+saturate(LN.z)*.35+saturate(1.-P.z/500.)*.14+fine*.12);
WNl=normalize(normalize(LN)+dn*.8);
return lerp(c*float3(.62,.56,.5),lerp(float3(.022,.032,.011),float3(.075,.09,.03),fine),moss*.8);
"""


def woodbark(m):
    m.set_editor_property('tangent_space_normal', False); m.set_editor_property('used_with_instanced_static_meshes', True)
    ln = node(m, unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_INSTANCE)
    link(node(m, unreal.MaterialExpressionVertexNormalWS), ln, '')
    c = custom(m, WOODBARK, {'P': node(m, unreal.MaterialExpressionLocalPosition), 'LN': ln, 'D': tobj(m, '/Game/Art/ChultNature/T_tree_bark_03_diff_2k'), 'NM': tobj(m, '/Game/Art/ChultNature/T_tree_bark_03_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('WNl', F3)])
    back = node(m, unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); link(c, back, '', 'WNl')
    out(c, P.MP_BASE_COLOR); out(back, P.MP_NORMAL); out(const(m, .9), P.MP_ROUGHNESS); out(const(m, .2), P.MP_SPECULAR)


CASTLE = os.path.join(os.path.dirname(SRC), 'Castle')


def court(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m); N = ST.SAMPLERTYPE_NORMAL
    pair = lambda a, b, name: {a: tobj(m, f'{TEXDIR}/T_{name}_diff'), b: tobj(m, f'{TEXDIR}/T_{name}_nor_dx', N)}
    c = custom(m, COURT, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VC': v, 'VA': (v, 'A'),
                          'Ground': scalar(m, 'Ground', 900.), **pair('BD', 'BN', 'stone_wall_04'), **pair('LD', 'LN', 'medieval_blocks_03'),
                          **pair('SD', 'SN', 'mossy_cobblestone'), **pair('GD', 'GN', 'forrest_ground_01'), **pair('TD', 'TN', 'grey_roof_tiles_02'),
                          'WD': tobj(m, '/Game/Art/Textures/WeatheredTimber/T_weathered_brown_planks_diff_2k'), 'WNM': tobj(m, '/Game/Art/Textures/WeatheredTimber/T_weathered_brown_planks_nor_dx_2k', N)},
               extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .3), P.MP_SPECULAR)


# (2026-12-23) the floor of the wood the castle came with: moss, roots and needles (forrest_ground_01, at two scales so it does not
# repeat), dark leaf litter in drifts (the Feywild's brown_mud_leaves_01), the desert's sand blown in over it toward its ragged edge
# (vertex alpha, 1 deep in the wood). Normals in world space.
WOOD = NOISE + r"""
float3 n0=normalize(Vn);float near=1.-smoothstep(1500.,6000.,length(P-Cam));
float2 u1=P.xy/210.,u2=float2(P.y,-P.x)/560.+.31;
float3 a=Texture2DSample(GD,GDSampler,u1).rgb,b=Texture2DSample(GD,GDSampler,u2).rgb;
float big=F.B(P.xy/640.),mid=F.N(P.xy/110.),fine=F.N(P.xy/7.);
float3 green=lerp(a,b,.35)*lerp(float3(.42,.6,.28),float3(.66,.78,.42),big);
float3 lit=Texture2DSample(LD,LDSampler,P.xy/260.).rgb*float3(.8,.72,.6);
float litter=smoothstep(.5,.68,F.N(P.xy/380.+9.)*.7+mid*.3+fine*.05);
float3 c=lerp(green,lit,litter);
float2 nm=lerp(Texture2DSample(GN,GNSampler,u1).rg,Texture2DSample(LN,LNSampler,P.xy/260.).rg,litter)*2-1;
float sand=1.-smoothstep(.25,.8,VA+.35*(mid-.5)+.2*(fine-.5));
c=lerp(c,float3(.56,.36,.2)*lerp(.92,1.05,fine),sand*.92);
WN=normalize(n0+float3(nm*.9*near*(1.-.7*sand),0));
return c;
"""


def wood(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m); N = ST.SAMPLERTYPE_NORMAL; FEY = '/Game/Art/Feywild'
    c = custom(m, WOOD, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VA': (v, 'A'),
                         'GD': tobj(m, f'{TEXDIR}/T_forrest_ground_01_diff'), 'GN': tobj(m, f'{TEXDIR}/T_forrest_ground_01_nor_dx', N),
                         'LD': tobj(m, f'{FEY}/T_brown_mud_leaves_01_diff_2k'), 'LN': tobj(m, f'{FEY}/T_brown_mud_leaves_01_nor_dx_2k', N)}, extra=[('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(const(m, .93), P.MP_ROUGHNESS); out(c, P.MP_NORMAL, 'WN'); out(const(m, .25), P.MP_SPECULAR)


# (2026-12-23, E6) ice (vertex alpha 1: glacier and pool ice, cracked, clouded, clear blue where it is deep) and the frozen world's dark
# rock (alpha 0), snow lying on whatever is flat enough. The Chult cliff's relief on the rock.
FROST = NOISE + r"""
float3 n0=normalize(Vn);float3 a=pow(abs(n0),4.);a/=a.x+a.y+a.z;float dist=length(P-Cam);float near=1.-smoothstep(2500.,9000.,dist);
float3 Vv=normalize(Cam-P);float2 q=a.z>.5?P.xy:(a.x>a.y?P.yz:P.xz);
float big=F.B(q/420.+3.),mid=F.N(q/95.),fine=F.N(q/9.);
float3 c;float3 g=0;
if(VA>.5)
{
    // the cracks: straight-sided plates (the borders between the nearest and next cells), big ones at the surface, others deeper
    struct K_{float C(float2 x,float w){float2 i=floor(x),f=x-i;float2 b=0;float m=9.,e=9.;float2 o[9];int n=0;[loop]for(int yy=-1;yy<=1;yy++)[loop]for(int xx=-1;xx<=1;xx++){float2 c0=i+float2(xx,yy);float2 h=frac(sin(float2(dot(c0,float2(127.1,311.7)),dot(c0,float2(269.5,183.3))))*43758.5453);o[n]=float2(xx,yy)+h-f;float d=dot(o[n],o[n]);if(d<m){m=d;b=o[n];}n++;}
        [loop]for(int j=0;j<9;j++){float2 r=o[j]-b;if(dot(r,r)>1e-5)e=min(e,dot(.5*(o[j]+b),normalize(r)));}return 1.-smoothstep(0.,w,e);}}K;
    // cracks at two depths, the lower ones shifted by the eye as they lie under the surface
    float2 dv=(a.z>.5?Vv.xy:(a.x>a.y?Vv.yz:Vv.xz))/max(.35,abs(dot(Vv,n0)));
    float2 q1=q+9.*float2(F.N(q/23.),F.N(q/23.+7.)),q2=q-dv*26.+12.*float2(F.N(q/40.+4.),F.N(q/40.+9.));
    float some=smoothstep(.38,.62,F.N(q/170.+13.));                                              // (a crack runs, thins out, stops)
    float k1=K.C(q1/float2(330.,240.),.011)*lerp(.25,1.,some),k2=K.C(q2/150.+5.,.05)*.8,k3=K.C(q1/82.+2.,.022)*(1.-some);
    float deep=smoothstep(.3,.72,F.B((q-dv*40.)/330.+8.));
    c=lerp(float3(.42,.57,.68),float3(.1,.22,.34),deep);
    c=lerp(c,float3(.5,.66,.76),k2*.35);c=lerp(c,float3(.78,.86,.92),max(k1*.75,k3*.4)*near);
    float cloud=smoothstep(.56,.8,F.B(q/140.+11.));c=lerp(c,float3(.62,.74,.81),cloud*.45);
    c*=VC.rgb;Rough=lerp(.09,.32,max(cloud,k1*.6))+.1*fine;
    g=float3(F.N(P.yz/38.)-.5,F.N(P.xz/38.+3.)-.5,F.N(P.xy/38.+6.)-.5)*.16*near+float3(F.N(P.yz/210.)-.5,F.N(P.xz/210.+3.)-.5,0)*.3*(1.-a.z);
    float dust=max(smoothstep(.5,.78,n0.z)*smoothstep(.5,.72,big*.8+mid*.25),1.-smoothstep(.56,.8,VA+(mid-.5)*.2+(fine-.5)*.05));                       // snow blown across it, in sheets
    c=lerp(c,float3(.76,.81,.88),dust*.85);Rough=lerp(Rough,.85,dust);
}
else
{
    float3 tex=Texture2DSample(TD,TDSampler,P.yz/360.).rgb*a.x+Texture2DSample(TD,TDSampler,P.xz/360.).rgb*a.y+Texture2DSample(TD,TDSampler,P.xy/360.).rgb*a.z;
    float l=dot(tex,float3(.3,.55,.15));
    float2 mx=Texture2DSample(CN,CNSampler,P.yz/950.).rg*2-1,my=Texture2DSample(CN,CNSampler,P.xz/950.).rg*2-1;
    g=float3(0,mx.x,-mx.y)*a.x*sign(n0.x)+float3(my.x,0,-my.y)*a.y*sign(n0.y);
    c=lerp(float3(.1,.115,.14),float3(.23,.245,.275),saturate((l-.2)/.42))*lerp(.8,1.12,big)*VC.rgb;
    float rime=smoothstep(.5,.8,F.N(float2((P.x+P.y)/70.,P.z/420.))*.7+mid*.35);c=lerp(c,float3(.5,.6,.68),rime*.5);   // ice run down its faces
    float lie=smoothstep(.5,.7,n0.z+(mid-.5)*.34+(fine-.5)*.1+(l-.4)*.5);c=lerp(c,float3(.78,.82,.88),lie);g*=1.-.8*lie;Rough=lerp(lerp(.75,.35,rime),.88,lie);
}
WN=normalize(n0+g*.8);
return c;
"""


def frost(m):
    m.set_editor_property('tangent_space_normal', False); v = vc(m)
    c = custom(m, FROST, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VC': v, 'VA': (v, 'A'),
                          'TD': tobj(m, f'{TEXDIR}/T_worn_rock_natural_01_diff'), 'CN': tobj(m, f'{GORGE}/T_cliff_side_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .5), P.MP_SPECULAR)


# (2026-12-23) the fallen ship's timber: one weathered grain (rough_wood) cut into planks by the mesh's own UVs (x cm along the grain,
# y planks across), each its own piece of the photo and its own shade, caulked seams, butt joints, blown sand on what lies flat.
# Colour a tint; alpha a plank's width / 100.
WRECK = NOISE + r"""
float w=max(VA*100.,6.);float id=floor(UV.y+1e-4),f=saturate(UV.y-id);
float h=frac(sin(id*12.9898+4.1)*43758.5453);float a=UV.x+h*977.,L=430.+190.*h,s=floor(a/L),fr=frac(a/L);
float h2=frac(sin(id*78.233+s*37.719)*43758.5453);
float2 uv=float2((f-.5)*w/190.+h2*5.3,a/190.);
float2 gx=float2(ddx(UV.y)*w,ddx(UV.x))/190.,gy=float2(ddy(UV.y)*w,ddy(UV.x))/190.;
gx=clamp(gx,-.3,.3);gy=clamp(gy,-.3,.3);
float3 d=D.SampleGrad(DSampler,uv,gx,gy).rgb;float3 nm=float3(NM.SampleGrad(NMSampler,uv,gx,gy).rg*2-1,0);
float px=max(fwidth(UV.x),fwidth(UV.y)*w);                                      // (cm a pixel: seams fade out rather than shimmer)
float e=min(f,1.-f)*w,seam=(1.-smoothstep(.3,1.5+px*.5,e))*saturate(2.2/max(px,1.));
float jt=(1.-smoothstep(.3,1.2+px*.5,min(fr,1.-fr)*L))*saturate(2./max(px,1.));
float3 c=d*VC*2.15*lerp(.74,1.18,h2);
float3 n0=normalize(Vn);float big=F.B(P.xy/300.),fine=lerp(.5,F.N(P.xy/7.),saturate(3./max(px,.1)));
c*=lerp(.8,1.08,F.N(float2(UV.x/60.,P.z/26.)));
c*=1.-.78*max(seam,jt);
float sand=smoothstep(.8,.97,n0.z)*smoothstep(.6,.86,big*.85+fine*.14+.22*seam);
c=lerp(c,float3(.56,.36,.2)*lerp(.88,1.06,fine),sand*.72);
float ed=(f<.5?1.:-1.)*seam*.7*saturate(1./max(px,.1));                       // (12-27: and their bevels, sooner)
TN=normalize(float3(nm.y*.9*(1.-sand),(nm.x*.9+ed)*(1.-sand),1.));
return c;
"""


def wreck(m):
    v = vc(m); T = '/Game/Art/Textures/WeatheredTimber/T_rough_wood'
    c = custom(m, WRECK, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate, coordinate_index=0), 'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'VC': v, 'VA': (v, 'A'),
                          'D': tobj(m, f'{T}_diff_2k'), 'NM': tobj(m, f'{T}_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('TN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_NORMAL, 'TN'); out(const(m, .86), P.MP_ROUGHNESS); out(const(m, .25), P.MP_SPECULAR)


# (2026-12-24) the wreck's canvas: the ship's sail cloth (M_ShipSail) weathered by the fall and the sun: greyer, tarred and rust-stained
# in runs, sand worked into it. (The ship's own is nearly white in this light.)
SAIL = NOISE + r"""
float across=frac(UV.x*150/62),down=frac(UV.y*150/250);
float seam=(1-.3*(1-smoothstep(0,.05,across)))*(1-.2*saturate(1-abs(down-.5)*40));
float big=F.B(P.xy/170.+P.z/210.),run=F.B(float2((P.x+P.y)/26.,P.z/310.)),fine=F.N(UV*150/3.);
float3 c=float3(.41,.35,.27)*lerp(.72,1.12,big)*lerp(.9,1.05,fine)*seam;
c=lerp(c,float3(.2,.13,.08),smoothstep(.56,.8,run)*.5);
c=lerp(c,float3(.5,.33,.19),smoothstep(.5,.75,F.B(P.xy/60.+3.))*saturate(normalize(Vn).z)*.6);
Sub=c*float3(.62,.5,.34);
return c;
"""


def sail(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    c = custom(m, SAIL, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'P': wp(m), 'Vn': node(m, unreal.MaterialExpressionVertexNormalWS)}, extra=[('Sub', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_SUBSURFACE_COLOR, 'Sub'); out(const(m, .92), P.MP_ROUGHNESS); out(const(m, .2), P.MP_SPECULAR)


# (2026-12-24) the lane the blue dragon's lightning will take, showing in the ice: a cold light under the surface that gathers through
# the wind-up (Warn 0..1), its edges faint and broken, veins of charge creeping along it; the whole of it blazing while the bolt runs (Live).
# UV x metres along it, y -1..1 across; vertex alpha its ends.
LANE = NOISE + r"""
float e=abs(UV.y);float2 q=float2(UV.x*1.1,UV.y*1.5);
float2 w=q+.5*float2(F.B(q*1.7+T*.35),F.B(q*1.7+9.-T*.3));
float v1=1-abs(F.N(w*2.3+float2(-T*.9,0))*2-1),v2=1-abs(F.N(w*5.1+float2(-T*1.7,3.))*2-1);
float vein=pow(saturate(v1),14)*1.2+pow(saturate(v2),18)*.7;
float edge=smoothstep(.8,.955,e)*(1-smoothstep(.965,1.,e)),fill=1-smoothstep(.86,1.,e);
float fl=.75+.25*sin(T*(22+30*Warn))*F.N(float2(T*9.,UV.x*.3));
float g=smoothstep(0,.35,Warn)*(.35+.65*Warn);
float3 c=float3(.16,.44,1.)*(fill*(.15+.3*Warn)+edge*(.15+.35*Warn)*F.N(float2(UV.x*1.7,UV.y*2.+4.)))+float3(.5,.75,1.)*vein*fill*(.25+2.6*Warn*Warn);
c=c*g*fl*3.+float3(.35,.6,1.)*fill*Live*(.5+2.6*vein);
return c*VA;
"""


def lane(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('use_translucency_vertex_fog', False)
    c = custom(m, LANE, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'VA': (vc(m), 'A'), 'T': node(m, unreal.MaterialExpressionTime), 'Warn': scalar(m, 'Warn', 0.), 'Live': scalar(m, 'Live', 0.)})
    out(c, P.MP_EMISSIVE_COLOR)


# (2026-12-25) E8's Sea: a floor kilometres wide seen from a rat's height, so its clouds are broad and its stars lie in jittered cells,
# each size of them fading out before it would shimmer.
ASTRAL = NOISE + r"""
struct S{float2 h(float2 p){p=frac(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.xx+p.yx)*p.xy);}
 float star(float2 p,float r,float T){float2 c=floor(p),f=p-c;float2 o=h(c)*.7+.15,k=h(c+57.);float d=length(f-o);return step(.55,k.x)*smoothstep(r*(.4+k.y),0.,d)*(.65+.35*sin(T*(.6+k.y*1.7)+k.x*40.));}};
S s;float D=length(P-Cam);float2 q=P.xy/9000.;
float2 w=float2(F.B(q*.7+T*.006),F.B(q*.7+17.-T*.005))-.5;
float a=F.B(q+w*2.2+T*.004),b=F.B(q*2.3-w*2.8+31.),v=F.B(q*.45+7.+w);
float cloud=smoothstep(.42,.78,a*.7+b*.35),vein=pow(saturate(1.-abs(F.B(q*1.6+w*3.+3.)*2.-1.)),7.);
float3 c=lerp(float3(.006,.008,.03),float3(.075,.03,.17),cloud);c=lerp(c,float3(.02,.085,.2),smoothstep(.45,.75,v)*cloud);c+=float3(.16,.1,.34)*vein*(.25+cloud)*.6;
float st=s.star(P.xy/330.,.05,T)*(1.-smoothstep(9000.,20000.,D))*1.1+s.star(P.xy/1150.+3.7,.034,T)*(1.-smoothstep(26000.,60000.,D))*1.7+s.star(P.xy/4200.+9.1,.022,T)*(1.-smoothstep(90000.,190000.,D))*2.;
return (c+st*float3(.75,.85,1.))*Bright;
"""


def astral(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    out(custom(m, ASTRAL, {'P': wp(m), 'Cam': camrel(m), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 1.6)}), P.MP_EMISSIVE_COLOR)


# (2026-12-25, the flight home) the same Astral all round him, by direction: three planes blended, the stars on the sky's six faces
ASTRAL_SKY = NOISE + r"""
struct S{float2 h(float2 p){p=frac(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.xx+p.yx)*p.xy);}
 float star(float2 p,float r,float T){float2 c=floor(p),f=p-c;float2 o=h(c)*.7+.15,k=h(c+57.);float d=length(f-o);return step(.55,k.x)*smoothstep(r*(.4+k.y),0.,d)*(.65+.35*sin(T*(.6+k.y*1.7)+k.x*40.));}};
S s;float3 d=-normalize(D),a=abs(d),w3=pow(a,2.5);w3/=w3.x+w3.y+w3.z;float3 c=0;
for(int i=0;i<3;i++){float k=i==0?w3.x:i==1?w3.y:w3.z;if(k<.004)continue;
 float2 q=(i==0?d.yz:i==1?d.xz+9.:d.xy+23.)*1.5;float2 w=float2(F.B(q*.7+T*.006),F.B(q*.7+17.-T*.005))-.5;
 float n=F.B(q+w*2.2+T*.004),b=F.B(q*2.3-w*2.8+31.),v=F.B(q*.45+7.+w);
 float cloud=smoothstep(.42,.78,n*.7+b*.35),vein=pow(saturate(1.-abs(F.B(q*1.6+w*3.+3.)*2.-1.)),7.);
 float3 e=lerp(float3(.006,.008,.03),float3(.085,.032,.19),cloud);e=lerp(e,float3(.02,.09,.21),smoothstep(.45,.75,v)*cloud);e+=float3(.16,.1,.34)*vein*(.25+cloud)*.6;c+=e*k;}
float2 f=a.x>a.y&&a.x>a.z?d.yz/a.x+float2(sign(d.x)*5.,0):a.y>a.z?d.xz/a.y+float2(sign(d.y)*5.,20.):d.xy/a.z+float2(sign(d.z)*5.,40.);
float st=s.star(f*70.,.075,T)*.5+s.star(f*31.+3.7,.05,T)*1.1+s.star(f*11.+9.1,.03,T)*2.2;
return (c+st*float3(.75,.85,1.))*Bright;
"""


def astral_sky(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    out(custom(m, ASTRAL_SKY, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 1.15)}), P.MP_EMISSIVE_COLOR)


RIFT = NOISE + r"""
float y=1.-UV.y,x=(UV.x-.5)*2.;float mid=.16*(F.N(float2(y*3.,2.))-.5)+.05*(F.N(float2(y*11.,5.))-.5);
float env=pow(saturate(sin(3.14159*saturate(y))),.75);float hw=.17*(1.+.55*Sw)*env*(.7+.6*F.N(float2(y*6.,x>mid?3.:8.)))+.0005;
float e=abs(x-mid);float2 q=float2(x*3.,y*4.);float wob=F.B(q*1.4+float2(T*.05,-T*.12));
float in_=smoothstep(hw,hw*.72,e+.03*(wob-.5)),core=exp(-pow(e/(hw*.34+.002),2.))*env,halo=exp(-e/(.13*env+.012))*env;
float ray=F.B(float2(atan2(x-mid,(y-.45)*.5+.0001)*5.,T*.07))*exp(-length(float2(x-mid,(y-.45)*.8))*3.4);
float3 sea=lerp(float3(.02,.015,.09),float3(.3,.12,.62),smoothstep(.35,.7,F.B(q*2.2+T*.03)));
float3 c=lerp(float3(1.,.72,.42)*1.5,sea,in_)+float3(1.,.74,.4)*core*3.2+float3(.8,.5,1.)*exp(-abs(e-hw)/.012)*env*2.2;
c*=1.+.7*Sw;Op=saturate(in_*.96+halo*(.55+.3*Sw)+ray*(.3+.35*Sw)*env+core)*smoothstep(1.,.8,abs(x))*smoothstep(0.,.04,y)*smoothstep(1.,.96,y);
return c;
"""


def rift(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('use_translucency_vertex_fog', False)
    c = custom(m, RIFT, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'T': node(m, unreal.MaterialExpressionTime), 'Sw': scalar(m, 'Swell', 0.)}, extra=[('Op', F1)])   # (Swell: DesertTrio.cpp, the last fight's clock)
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


# (2026-12-25, the last fight) what the red dragon's fire does to the floor: heat in the vertices' red, soot in their alpha; also its
# rolling balls (all heat) and the shadow under a rock in the air (all soot).
SCORCH = NOISE + r"""
float n=F.B(UV*1.3+3.),c=F.B(UV*3.7+n*1.5),d=F.B(UV*.9+7.);
float v=pow(saturate(1.-abs(F.B(UV*2.1+n)*2.-1.)*1.6),3.);
float g=saturate(Heat*1.35-c*.75*(1.-.4*Heat)),fl=.7+.3*F.N(UV*2.+float2(T*1.3,T*.9));
Op=max(smoothstep(.1+.4*d,.5+.4*d,VA*1.15)*lerp(.45,.8,c),saturate(g*1.5)*saturate(VA*2.5));
return (float3(1.,.13,.01)*g*(.25+.9*c)*1.3+float3(1.,.42,.07)*v*Heat*2.2+float3(1.,.6,.2)*pow(g,5.)*.5)*fl;
"""
def scorch(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    c = custom(m, SCORCH, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'Heat': (vc(m), 'R'), 'VA': (vc(m), 'A'), 'T': node(m, unreal.MaterialExpressionTime)}, extra=[('Op', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


# its breath, a billboard of the flipbook's fire (8 x 8); instance data: frame, heat, opacity
PUFF = r"""
float f=fmod(max(Frame,0.),64.),i=floor(f),j=fmod(i+1.,64.);float2 a=(float2(fmod(i,8.),floor(i/8.))+UV)/8.,b=(float2(fmod(j,8.),floor(j/8.))+UV)/8.;
float4 A=Texture2DSample(Tex,TexSampler,a),B=Texture2DSample(Tex,TexSampler,b);float3 c=lerp(A.rgb,B.rgb,f-i);float l=max(c.r,max(c.g,c.b));
float2 d=UV*2.-1.;float e=saturate(1.15-dot(d,d));
Op=saturate(l*1.5)*e*Opacity*.8;return lerp(float3(1.,.09,.005),float3(1.,.42,.06),saturate(l*Heat*1.2))*(.5+2.2*Heat*l);
"""
def dragon_puff(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('used_with_instanced_static_meshes', True)
    d = [node(m, unreal.MaterialExpressionPerInstanceCustomData, data_index=i) for i in range(3)]
    c = custom(m, PUFF, {'Tex': node(m, unreal.MaterialExpressionTextureObject, texture=unreal.load_asset('/Game/Art/ChultTemple/Fire/T_JetFireBall')), 'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'Frame': d[0], 'Heat': d[1], 'Opacity': d[2]}, extra=[('Op', F1)]); out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


# the blue dragon's own materials (import_blue_dragon.py), its blues turned to reds, its pale belly and horns left
RED = 'float m=max(C.b,.01);float b=saturate((C.b-min(C.r,C.g))/m*4.-.3)*saturate((C.b-max(C.r,C.g)*.7)/m*8.);float l=max(C.b,C.g);return lerp(C*float3(1.05,.93,.8),float3(l*1.15+.015,l*l*.42+C.g*.06,l*.07),b);'
def red_dragon(m, part):
    m.set_editor_property('used_with_skeletal_mesh', True); D = '/Game/Characters/BlueDragon/T_BlueDragon_'
    def tex(role, kind=ST.SAMPLERTYPE_COLOR): return node(m, unreal.MaterialExpressionTextureSample, texture=unreal.load_asset(D + role), sampler_type=kind)
    c = custom(m, RED, {'C': (tex('D'), 'RGB') if part == 'Skin' else vc(m)}); out(c, P.MP_BASE_COLOR)
    if part == 'Skin': out(tex('N', ST.SAMPLERTYPE_NORMAL), P.MP_NORMAL, 'RGB'); orm = tex('ORM', ST.SAMPLERTYPE_MASKS); out(orm, P.MP_ROUGHNESS, 'G'); out(orm, P.MP_AMBIENT_OCCLUSION, 'R'); out(const(m, .5), P.MP_SPECULAR); return
    if part == 'Membrane':
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); m.set_editor_property('two_sided', True); k = node(m, unreal.MaterialExpressionMultiply, const_b=.95); link(c, k, 'A'); out(k, P.MP_SUBSURFACE_COLOR)
    if part == 'Eye': k = node(m, unreal.MaterialExpressionMultiply, const_b=.35); link(c, k, 'A'); out(k, P.MP_EMISSIVE_COLOR)
    out(const(m, {'Horn': .42, 'Membrane': .5, 'Eye': .08}[part]), P.MP_ROUGHNESS); out(const(m, .5), P.MP_SPECULAR)


# (2026-12-27, the worlds mending: DesertMend.cpp) Pieces of the nine worlds that fly home and lock together. Everything is read in the
# mesh's own frame (LocalPosition, local normal), so a piece carries its surface with it as it tumbles and the surface runs on across a
# mended break. Two photographs by the vertex alpha (0 the first, 1 the second), tinted by the colour (.5 as photographed). UV.x: a broken
# face, which glows with the Astral's oil while the world is apart (Glow); UV.y: a window or lamp, lit once Lit passes that number.
MEND = NOISE + r"""
float3 n=normalize(LN),w=pow(abs(n),5.);w/=dot(w,1.);float2 px=P.yz*float2(1,-1),py=P.xz*float2(1,-1),pz=P.xy;
#define MT(T,S,K) (Texture2DSample(T,T##Sampler,px/S).K*w.x+Texture2DSample(T,T##Sampler,py/S).K*w.y+Texture2DSample(T,T##Sampler,pz/S).K*w.z)
float2 q=float2(P.x+P.y*.3,P.y+P.z);float big=F.B(q/310.),fine=F.N(q/23.);
float k=smoothstep(.32,.68,VA+(fine-.5)*.36*step(.01,VA)*step(VA,.99));
float3 c=lerp(MT(D,TA,rgb),MT(D2,TB,rgb),k)*VC*2.*lerp(.84,1.1,big);
float2 a=lerp(Texture2DSample(NM,NMSampler,px/TA).rg,Texture2DSample(NM2,NM2Sampler,px/TB).rg,k)*2-1,b=lerp(Texture2DSample(NM,NMSampler,py/TA).rg,Texture2DSample(NM2,NM2Sampler,py/TB).rg,k)*2-1,e=lerp(Texture2DSample(NM,NMSampler,pz/TA).rg,Texture2DSample(NM2,NM2Sampler,pz/TB).rg,k)*2-1;
WNl=normalize(n+(float3(0,a.x,-a.y)*w.x+float3(b.x,0,-b.y)*w.y+float3(e.x,e.y,0)*w.z)*.8);
float lamp=step(.02,UV.y),on=smoothstep(UV.y-.04,UV.y+.04,Lit*1.1);
c=lerp(c,float3(.018,.022,.03),lamp);Rough=lerp(.86,.2,lamp);
float h=F.B(q/170.+T*.11)*1.6+T*.07;float3 oil=.5+.5*cos(6.283*(h+float3(0.,.36,.62)));
float vein=pow(saturate(1.-abs(F.B(q/95.+3.+T*.05)*2.-1.)),4.);
float3 g=lerp(float3(1.,.5,.16),oil*oil*float3(1.,.5,1.25),.7)*(.12+1.9*vein);
Em=saturate(UV.x)*Glow*g*.62+lamp*on*VC*VC*1.15;c*=1.-.75*saturate(UV.x)*saturate(Glow);
return c;
"""


def mend(m):
    m.set_editor_property('tangent_space_normal', False)
    ln = node(m, unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL); link(node(m, unreal.MaterialExpressionVertexNormalWS), ln, '')
    def tp(name, tex, normal=False): return node(m, unreal.MaterialExpressionTextureObjectParameter, parameter_name=name, texture=unreal.load_asset(f'{TEXDIR}/T_{tex}'), sampler_type=ST.SAMPLERTYPE_NORMAL if normal else ST.SAMPLERTYPE_COLOR)
    v = vc(m)
    c = custom(m, MEND, {'P': node(m, unreal.MaterialExpressionLocalPosition), 'LN': ln, 'VC': v, 'VA': (v, 'A'), 'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'T': node(m, unreal.MaterialExpressionTime), 'D': tp('D', 'rock_face_diff'), 'NM': tp('NM', 'rock_face_nor_dx', True),
                         'D2': tp('D2', 'rock_face_diff'), 'NM2': tp('NM2', 'rock_face_nor_dx', True), 'TA': scalar(m, 'TA', 300.), 'TB': scalar(m, 'TB', 500.), 'Glow': scalar(m, 'Glow', 0.), 'Lit': scalar(m, 'Lit', 0.)}, extra=[('Rough', F1), ('WNl', F3), ('Em', F3)])
    back = node(m, unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); link(c, back, '', 'WNl')
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_EMISSIVE_COLOR, 'Em'); out(back, P.MP_NORMAL); out(const(m, .3), P.MP_SPECULAR)


# light in the air: motes, the flash where a piece locks home, the seams as they close. Vertex colour, its alpha the strength; soft to the quad's edges.
def mend_glow(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('use_translucency_vertex_fog', False)
    v = vc(m); out(custom(m, 'float r=saturate(1.-length(UV*2.-1.));return VC*VA*Glow*(r*r*.9+pow(r,9.)*3.);', {'VC': v, 'VA': (v, 'A'), 'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'Glow': scalar(m, 'Glow', 3.)}), P.MP_EMISSIVE_COLOR)


for name in ('aerial_beach_01', 'worn_rock_natural_01', 'rock_face'):
    for role in ('diff', 'nor_dx', 'rough'): photo(name, role)
for name, fn in (('M_DesertSand', sand), ('M_DesertRock', rock), ('M_DesertSky', sky), ('M_DesertPaint', paint), ('M_DesertTurf', turf), ('M_DesertWater', water),
                 ('M_DesertDust', dust), ('M_DesertGrain', grain), ('M_DesertDrift', drift), ('M_DesertPrint', footprint)): material(name, fn)
material('M_DesertWindSand', lambda m: sand(m, wind=True))
material('M_DesertSnow', lambda m: sand(m, wind=True, snow=True))
material('M_DesertFrost', frost)
material('M_DesertWeatheredRock', lambda m: rock(m, weathered=True))
for name in ('stone_wall_04', 'medieval_blocks_03', 'mossy_cobblestone', 'forrest_ground_01', 'grey_roof_tiles_02'):
    for role in ('diff', 'nor_dx'): photo(name, role, CASTLE)
material('M_DesertCourt', court)
material('M_DesertWood', wood)
material('M_DesertBark', woodbark)
material('M_DesertWreck', wreck)
material('M_DesertLane', lane)
material('M_DesertSail', sail)
material('M_DesertAstral', astral)
material('M_DesertRift', rift)
material('M_DesertAstralSky', astral_sky)
material('M_DesertBanner', banner)
material('M_MendPiece', mend)
material('M_MendGlow', mend_glow)
material('M_DesertScorch', scorch)
material('M_DragonPuff', dragon_puff)
for part in ('Skin', 'Horn', 'Membrane', 'Eye'): material(f'M_RedDragon{part}', lambda m, part=part: red_dragon(m, part))
unreal.log('CHUCK_DESERT_ASSETS done')
