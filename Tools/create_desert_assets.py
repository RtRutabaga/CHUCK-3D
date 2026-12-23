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
  M_DesertCourt  (2026-12-22, E5) the courtyard's ashlar, its flagstones and the ship deck's planks (vertex alpha picks them).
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


def photo(asset, role):
    """(2026-12-18) A Poly Haven 2K photo map from SourceAssets/Props/Desert/Textures, imported once (CHUCK_DESERT_REIMPORT=1 again)."""
    name = f'T_{asset}_{role}'
    tex = unreal.load_asset(f'{TEXDIR}/{name}') if ASSETS.does_asset_exist(f'{TEXDIR}/{name}') else None
    if tex and not os.environ.get('CHUCK_DESERT_REIMPORT'): return tex
    ASSETS.make_directory(TEXDIR)
    task = unreal.AssetImportTask(); task.filename = os.path.join(SRC, f'{asset}_{role}_2k.jpg'); task.destination_path = TEXDIR; task.destination_name = name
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
#if CHUCK_WIND_SAND
float comb=smoothstep(.23,.7,swale*.62+patch*.38-.14*lee);
amp*=(.33+.67*comb);
// Rotate the second sample's relief back out of its texture frame.
float2 wide=float2(.94*r2.x-.34*r2.y,.34*r2.x+.94*r2.y);
rg=lerp(r1,wide,smoothstep(.23,.78,mid))*.88*amp;
c*=lerp(float3(.91,.84,.78),float3(1.04,1.035,1.02),smoothstep(.18,.76,swale));
#endif
float3 g=float3(wa*rg.x+w*rg.y,0);
float d1=dot(Texture2DSample(RD,RDSampler,u1).rgb,float3(.3,.55,.15));
c*=lerp(1.,lerp(.9,1.08,saturate((d1-.35)*2.5+.5)),amp*.7);
// far off, the wind's broad sheets and the dunes' streaky colour (the ripples' place)
float sheet=F.N(float2(q.x/1400.,q.y/240.));c*=lerp(1.,lerp(.95,1.04,sheet),smoothstep(1500.,5000.,dist));
// slipface: avalanche tongues down the face, finer and paler
float2 dn=normalize(n0.xy+1e-4);float2 ac=float2(-dn.y,dn.x);
float strk=F.N(float2(dot(p,ac)/38.,dot(p,dn)/420.));float t2s=F.N(float2(dot(p,ac)/9.,dot(p,dn)/90.));
c=lerp(c,c*lerp(.93,1.07,strk)*float3(1.03,1.01,.98),steep);
g+=float3(ac*(t2s-.5)*.1*steep,0);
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
    c*=lerp(1.,.7,d)*(1.+.16*rim)*lerp(1.,.84,scar);   // (first pass .8/.09 hardly read at his camera's distance)
    rough0=lerp(rough0,.95,d);
    rsh=lerp(rsh,1.,saturate(d*1.6+scar));   // (no ripples in the trodden floor: the first pass's trail was lost among their shadows)
}
c*=rsh;
// (idea 10) sparkle: quartz grains catching the low sun, a different few as the eye moves; real specular, so none in shadow. Cells
// grow with distance in steps of two, so they stay about a pixel
float cs=.22*exp2(floor(log2(max(1.,dist/260.))));float2 cell=floor(p/cs);
float3 Vv=normalize(Cam-P);float3 hv=normalize(Ls+Vv);
float pick=F.H(cell+floor(Vv.xy*14.)*7.31);
float sp=step(.985,pick)*(1.-smoothstep(400.,2600.,dist))*saturate(lit0*5.)*saturate(dot(n0,hv)*2.);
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


def sand(m, wind=False):
    m.set_editor_property('tangent_space_normal', False)
    code = f'#define CHUCK_WIND_SAND {int(wind)}\n' + SAND + '\n#undef CHUCK_WIND_SAND\n'
    c = custom(m, code, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m),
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
# One material for the castle's stone and the ship's deck, picked by vertex alpha: below .33 dressed ashlar (courses 44 cm,
# blocks 96 cm, every other course offset half a block, each block its own tint, recessed mortar; the project's CC0 castle_brick
# photo only as surface grain), .33-.66 the courtyard's flagstones (the CC0 grey_stone_path photo, warmed to a honey limestone,
# dust in its joints), above .66 a ship's deck (the CC0 weathered_brown_planks photo, planks along X). RGB tints it. Normals in
# world space. Dust from the desert collects low on the walls and in the joints.
COURT = NOISE + r"""
float3 n0=normalize(Vn);float3 c;float rough;float3 g=0;
float dist=length(P-Cam),near=1.-smoothstep(1500.,6000.,dist);
if(VA<.33)
{
    float2 uv;float3 tu,tv;
    if(n0.z>.75){uv=P.xy;tu=float3(1,0,0);tv=float3(0,1,0);}
    else if(abs(n0.x)>abs(n0.y)){uv=float2(P.y,P.z);tu=float3(0,1,0);tv=float3(0,0,1);}
    else{uv=float2(P.x,P.z);tu=float3(1,0,0);tv=float3(0,0,1);}
    float row=floor(uv.y/44.);float u=uv.x+(fmod(abs(row),2.)>.5?48.:0.);float col=floor(u/96.);
    float2 f=float2(frac(u/96.)*96.,frac(uv.y/44.)*44.);
    float edge=min(min(f.x,96.-f.x),min(f.y,44.-f.y));
    float mortar=1.-smoothstep(1.2,2.6,edge);float bevel=1.-smoothstep(2.6,6.,edge);
    float tint=F.H(float2(col*1.7+row*31.,row*.37+col*.11));
    float3 d=Texture2DSample(BD,BDSampler,uv/170.).rgb;float l=dot(d,float3(.3,.55,.15));
    c=lerp(float3(.70,.61,.47),float3(.80,.72,.57),tint)*lerp(.82,1.12,saturate((l-.15)*2.2));
    c*=lerp(.94,1.04,F.N(uv/23.+tint*9.));
    c=lerp(c,float3(.44,.38,.30),mortar);
    float2 nb=Texture2DSample(BN,BNSampler,uv/170.).rg*2-1;nb.y=-nb.y;
    float2 slope=float2(f.x<48.?-1.:1.,f.y<22.?-1.:1.)*float2(min(f.x,96.-f.x)<min(f.y,44.-f.y)?1.:0.,min(f.x,96.-f.x)<min(f.y,44.-f.y)?0.:1.);
    g=(tu*(nb.x*.35+slope.x*bevel*.45)+tv*(nb.y*.35+slope.y*bevel*.45))*near;
    float streak=F.N(float2(uv.x/30.,uv.y/400.));c*=lerp(1.,lerp(.86,1.03,streak),1.-n0.z*n0.z);   // rain and weather down the faces
    rough=lerp(.82,.95,mortar);
}
else if(VA<.66)
{
    float2 uv=P.xy/290.;
    float3 d=Texture2DSample(SD,SDSampler,uv).rgb;float l=dot(d,float3(.3,.55,.15));
    c=float3(.76,.66,.5)*lerp(.55,1.2,saturate((l-.12)*1.9));
    float joint=1.-smoothstep(.12,.3,l);c=lerp(c,float3(.62,.48,.32),joint*.65);   // blown sand in the joints
    c*=lerp(.93,1.05,F.B(P.xy/180.));
    float2 nf=Texture2DSample(SN,SNSampler,uv).rg*2-1;nf.y=-nf.y;
    g=float3(nf*.8,0)*near;rough=lerp(.78,.93,joint);
}
else
{
    float2 uv=float2(P.x/260.,P.y/260.);
    float3 d=Texture2DSample(WD,WDSampler,uv).rgb;
    c=d*float3(1.02,.95,.86)*1.08;
    float2 nw=Texture2DSample(WNM,WNMSampler,uv).rg*2-1;nw.y=-nw.y;
    g=float3(nw*.7,0)*near;rough=.8;
}
c*=VC.rgb;
float low=1.-smoothstep(0.,160.,P.z-Ground);c=lerp(c,c*float3(.96,.86,.7)+float3(.05,.03,.01),low*.6*(VA<.33?1.:.4));   // desert dust low down
Rough=rough;
WN=normalize(n0+g);
return c;
"""


def court(m):
    m.set_editor_property('tangent_space_normal', False)
    v = vc(m)
    c = custom(m, COURT, {'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'Cam': camrel(m), 'VC': v, 'VA': (v, 'A'),
                          'Ground': scalar(m, 'Ground', 900.),
                          'BD': tobj(m, '/Game/Art/City/Textures/T_castle_brick_02_red_diff'), 'BN': tobj(m, '/Game/Art/City/Textures/T_castle_brick_02_red_nor_dx', ST.SAMPLERTYPE_NORMAL),
                          'SD': tobj(m, '/Game/Art/Textures/PolyHaven/T_grey_stone_path_diff_2k'), 'SN': tobj(m, '/Game/Art/Textures/PolyHaven/T_grey_stone_path_nor_dx_2k', ST.SAMPLERTYPE_NORMAL),
                          'WD': tobj(m, '/Game/Art/Textures/WeatheredTimber/T_weathered_brown_planks_diff_2k'), 'WNM': tobj(m, '/Game/Art/Textures/WeatheredTimber/T_weathered_brown_planks_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)},
               extra=[('Rough', F1), ('WN', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'WN'); out(const(m, .3), P.MP_SPECULAR)


for name in ('aerial_beach_01', 'worn_rock_natural_01', 'rock_face'):
    for role in ('diff', 'nor_dx', 'rough'): photo(name, role)
for name, fn in (('M_DesertSand', sand), ('M_DesertRock', rock), ('M_DesertSky', sky), ('M_DesertPaint', paint), ('M_DesertTurf', turf), ('M_DesertWater', water),
                 ('M_DesertDust', dust), ('M_DesertGrain', grain), ('M_DesertDrift', drift), ('M_DesertPrint', footprint)): material(name, fn)
material('M_DesertWindSand', lambda m: sand(m, wind=True))
material('M_DesertWeatheredRock', lambda m: rock(m, weathered=True))
material('M_DesertCourt', court)
unreal.log('CHUCK_DESERT_ASSETS done')
