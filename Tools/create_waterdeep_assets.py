"""Waterdeep's better sea, stone, buildings and sky (Claude, 2026-12-28; docs/regions/WATERDEEP-RETURN.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding
CHUCK_WD_ONLY=M_WdStone[,...] rebuilds only those; CHUCK_WD_REIMPORT=1 imports the photos again. CC0 Poly Haven sources fetched by
Tools/Fetch-Waterdeep.ps1 into SourceAssets/Props/Waterdeep; textures go to /Game/Art/Waterdeep/Tex.

Everything built of boxes is world-aligned (no UVs): cm, projected along the face's own main axis.
  MPC_Waterdeep     Day (0 morning/evening, 1 the midday return), Sun (toward the sun), SeaScatter, SeaAbsorb.
  M_WdStone         dressed masonry on sides, cobbles on top; damp and weed below the quay's edge, grime at the ground.
  M_WdStoneFine     the ward's: paler sandstone blocks, squarer paving.
  M_WdPlaster       aged lime plaster: damp from the ground, streaks, patches fallen off the stone. Each house its own tint.
  M_WdPlasterFine   the ward's: whole and clean, colour from Tint (its instances MI_WdPlaster_<colour>).
  M_WdRoof          slates laid down the slope, moss in patches; M_WdRoofTile clay tiles.
  M_WdGlass         leaded diamond panes; some rooms lit in the morning and evening (Day 0).
  M_WdSky           the sky dome from a photographed sky (Sky, SunU, SunYaw, Exposure, SkyTint).
  M_HarborWater     (/Game/Art/Materials, kept there: the smoke check names it) the sea: Single Layer Water, waves, foam.
"""
import os
import unreal

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'SourceAssets', 'Props', 'Waterdeep')
DEST = '/Game/Art/Waterdeep'; TEXDIR = DEST + '/Tex'; WATER = '/Game/Art/Textures/Water'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST); ASSETS.make_directory(TEXDIR)
ONLY = [n.strip() for n in os.environ.get('CHUCK_WD_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType; TC = unreal.TextureCompressionSettings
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
def vector(m, name, v): return node(m, unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*v))
def wp(m): return node(m, unreal.MaterialExpressionWorldPosition)
def cam(m): return node(m, unreal.MaterialExpressionCameraPositionWS)
def nrm(m): return node(m, unreal.MaterialExpressionVertexNormalWS)
def tobj(m, tex, kind=ST.SAMPLERTYPE_COLOR): return node(m, unreal.MaterialExpressionTextureObject, texture=tex, sampler_type=kind)


def custom(m, code, inputs, kind=F3, extra=()):
    args = []; outs = []
    for name in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', name); args.append(i)
    for name, typ in extra: o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', typ); outs.append(o)
    c = node(m, unreal.MaterialExpressionCustom, code=code, inputs=args, output_type=kind, additional_outputs=outs)
    for name, e in inputs.items(): link(e[0], c, name, e[1]) if isinstance(e, tuple) else link(e, c, name)
    return c


def load(path): return unreal.load_asset(path) if ASSETS.does_asset_exist(path) else None


def photo(asset, role):
    name = f'T_{asset}_{role}'; tex = load(f'{TEXDIR}/{name}')
    if tex and not os.environ.get('CHUCK_WD_REIMPORT'): return tex
    task = unreal.AssetImportTask(); task.filename = os.path.join(SRC, 'Textures', f'{asset}_{role}_2k.jpg'); task.destination_path = TEXDIR; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = load(f'{TEXDIR}/{name}')
    if not tex: raise RuntimeError(f'{name}: import failed (run Tools/Fetch-Waterdeep.ps1 first)')
    tex.set_editor_property('srgb', role == 'diff')
    tex.set_editor_property('compression_settings', {'nor_dx': TC.TC_NORMALMAP, 'arm': TC.TC_MASKS}.get(role, TC.TC_DEFAULT))
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); unreal.log(f'CHUCK_WD_TEXTURE {name}')
    return tex


def sky(asset):
    name = f'T_{asset}'; tex = load(f'{TEXDIR}/{name}')
    if tex and not os.environ.get('CHUCK_WD_REIMPORT'): return tex
    # an .exr stays a flat 2D picture (an .hdr would become a cube); half precision, unpacked to BC6H
    task = unreal.AssetImportTask(); task.filename = os.path.join(SRC, 'Skies', f'{asset}_4k.exr'); task.destination_path = TEXDIR; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = load(f'{TEXDIR}/{name}')
    if not isinstance(tex, unreal.Texture2D): raise RuntimeError(f'{name}: not a flat picture: {tex}')
    tex.set_editor_property('srgb', False); tex.set_editor_property('compression_settings', TC.TC_HDR_COMPRESSED)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS); tex.set_editor_property('never_stream', True)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); unreal.log(f'CHUCK_WD_TEXTURE {name}')
    return tex


def material(name, build, folder=DEST):
    if ONLY and name not in ONLY: return
    mat = load(f'{folder}/{name}')
    if mat:   # (one call leaves some behind: again until none is left)
        for _ in range(40):
            if not LIB.get_num_material_expressions(mat): break
            LIB.delete_all_material_expressions(mat)
        if LIB.get_num_material_expressions(mat): raise RuntimeError(f'{name}: old nodes left')
    else: mat = TOOLS.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    build(mat); LIB.recompile_material(mat); ASSETS.save_loaded_asset(mat, only_if_is_dirty=False); unreal.log(f'CHUCK_WD_MATERIAL {name}')


# (2026-12-29, the user: the start near dusk again) The sea's own colour is the dusk one; DockMidday.cpp sets the midday one.
SEA = {'SeaScatter': (.0010, .0016, .0019, 0), 'SeaAbsorb': (.0125, .0072, .0062, 0)}
def collection():
    path = f'{DEST}/MPC_Waterdeep'; mpc = load(path)
    if not mpc:
        mpc = TOOLS.create_asset('MPC_Waterdeep', DEST, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
        sp = []; vp = []
        for n, v in (('Day', 0.),):
            q = unreal.CollectionScalarParameter(); q.set_editor_property('parameter_name', n); q.set_editor_property('default_value', v); sp.append(q)
        for n, v in (('Sun', (-.762, .639, .105, 0)), *SEA.items()):
            q = unreal.CollectionVectorParameter(); q.set_editor_property('parameter_name', n); q.set_editor_property('default_value', unreal.LinearColor(*v)); vp.append(q)
        mpc.set_editor_property('scalar_parameters', sp); mpc.set_editor_property('vector_parameters', vp)
        ASSETS.save_loaded_asset(mpc, only_if_is_dirty=False)
    else:   # (its entries kept, with the ids the materials know them by; only the values set)
        vp = list(mpc.get_editor_property('vector_parameters')); was = False
        for q in vp:
            v = SEA.get(str(q.get_editor_property('parameter_name'))); o = q.get_editor_property('default_value')
            if v and max(abs(o.r - v[0]), abs(o.g - v[1]), abs(o.b - v[2])) > 1e-5: q.set_editor_property('default_value', unreal.LinearColor(*v)); was = True
        if was: mpc.set_editor_property('vector_parameters', vp); ASSETS.save_loaded_asset(mpc, only_if_is_dirty=False); unreal.log('CHUCK_WD_SEA_SET')
    return mpc


MPC = collection()
def par(m, name): return node(m, unreal.MaterialExpressionCollectionParameter, collection=MPC, parameter_name=name)


# Shared HLSL. Wall(): the face's own projection for a box (its main horizontal axis), Top(): from above, Slope(): down a roof.
FN = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
    float3 Nm(float4 s){float2 a=s.xy*2-1;return float3(a,sqrt(saturate(1-dot(a,a))));}
};
Fn F;
'''


def look(m, col, rough=None, normal=None, ao=None, spec=None):
    m.set_editor_property('used_with_instanced_static_meshes', True); m.set_editor_property('tangent_space_normal', False)
    out(col, P.MP_BASE_COLOR)
    if normal: out(col, P.MP_NORMAL, normal)
    if rough: out(col, P.MP_ROUGHNESS, rough)
    if ao: out(col, P.MP_AMBIENT_OCCLUSION, ao)
    out(const(m, .35 if spec is None else spec), P.MP_SPECULAR)


def photos(m, wall, top=None):
    r = {}
    for key, asset in (('W', wall), ('T', top)):
        if not asset: continue
        r[key + 'c'] = tobj(m, photo(asset, 'diff')); r[key + 'n'] = tobj(m, photo(asset, 'nor_dx'), ST.SAMPLERTYPE_NORMAL); r[key + 'a'] = tobj(m, photo(asset, 'arm'), ST.SAMPLERTYPE_MASKS)
    return r


# ---------------------------------------------------------------- stone
# TINTW/TINTT: tints; SATW: how much of the photo's own colour stays
STONE = FN + r"""
float3 n=normalize(Vn);float3 an=abs(n);
bool bx=an.x>an.y;float2 u=bx?float2(P.y*(n.x>0?1:-1),-P.z):float2(P.x*(n.y>0?-1:1),-P.z);
float3 tu=bx?float3(0,n.x>0?1:-1,0):float3(n.y>0?-1:1,0,0),tv=float3(0,0,-1);
float2 cell=floor(float2(bx?P.x:P.y,0)/90.);
u/=WS;float2 t=P.xy/TS;
// two layings of each, chosen by a slow blotch, so the photo doesn't read as repeating
float m1=smoothstep(.42,.58,F.N(P.xy/310.+P.z/270.));
float2 u2=u*float2(1,1)+float2(.37,.0)+float2(0,floor(3*F.N(P.xy/900.))*.25);
float4 wc=lerp(Texture2DSample(Wc,WcSampler,u),Texture2DSample(Wc,WcSampler,u2),m1);
float3 wn=F.Nm(lerp(Texture2DSample(Wn,WnSampler,u),Texture2DSample(Wn,WnSampler,u2),m1));
float3 wa=lerp(Texture2DSample(Wa,WaSampler,u),Texture2DSample(Wa,WaSampler,u2),m1).xyz;
float2 t2=float2(-t.y,t.x)+.31;
float4 tc=lerp(Texture2DSample(Tc,TcSampler,t),Texture2DSample(Tc,TcSampler,t2),m1);
float3 tna=F.Nm(Texture2DSample(Tn,TnSampler,t)),tnb=F.Nm(Texture2DSample(Tn,TnSampler,t2));
float3 tn=lerp(tna,float3(tnb.y,-tnb.x,tnb.z),m1);
float3 ta=lerp(Texture2DSample(Ta,TaSampler,t),Texture2DSample(Ta,TaSampler,t2),m1).xyz;
float top=smoothstep(.6,.75,n.z);
float3 g=dot(wc.rgb,float3(.3,.59,.11));wc.rgb=lerp(g,wc.rgb,SATW)*TINTW;g=dot(tc.rgb,float3(.3,.59,.11));tc.rgb=lerp(g,tc.rgb,SATT)*TINTT;
float3 c=lerp(wc.rgb,tc.rgb,top);float3 arm=lerp(wa,ta,top);
float3 nw=normalize(tu*wn.x*1.15+tv*wn.y*1.15+n*wn.z);float3 nt=normalize(float3(tn.x*1.1,tn.y*1.1,tn.z*max(n.z,.2)));
Nr=normalize(lerp(nw,nt,top));
// age: big blotches, soot and splash low on the walls, green in the joints where it stays damp
float big=F.B(P.xy/620.+P.z/480.),mid=F.B((bx?P.yz:P.xz)/95.);
c*=lerp(.78,1.16,big)*lerp(.93,1.05,PR);
float low=(1-top)*saturate(1-(P.z-8)/lerp(40,130,mid));if(P.z<-6)low=0;c*=lerp(1,.66,low*GRIME);
float joint=saturate(1.15-arm.x)*1.6;float damp=smoothstep(.56,.8,F.B(P.xy/260.+3.3+P.z/200.));
c=lerp(c,float3(.075,.105,.035)*(.6+mid),saturate(joint*damp*MOSS*lerp(1,.6,top)));
// the harbour's edge: wet dark stone, weed thick at the waterline
float wet=(1-top)*smoothstep(-2,-26,P.z);float weed=(1-top)*smoothstep(-30,-52,P.z+18*(mid-.5));
c=lerp(c,c*.5,wet);c=lerp(c,float3(.028,.05,.018)*(.5+mid),weed*.85);
Ro=saturate(lerp(lerp(arm.y,.42,wet),.3,weed*.5)*lerp(1.,1.06,PR));Ao=arm.x;
return c;
"""


def stone(wall, ws, top, ts, tint_w, tint_t, sat_w, sat_t, grime, moss):
    def build(m):
        f3 = lambda v: 'float3(%s)' % ','.join(map(str, v))
        code = STONE.replace('WS', str(ws)).replace('TS', str(ts)).replace('TINTW', f3(tint_w)).replace('TINTT', f3(tint_t)).replace('SATW', str(sat_w)).replace('SATT', str(sat_t)).replace('GRIME', str(grime)).replace('MOSS', str(moss))
        ins = {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom)}; ins.update(photos(m, wall, top))
        c = custom(m, code, ins, extra=(('Nr', F3), ('Ro', F1), ('Ao', F1)))
        look(m, c, 'Ro', 'Nr', 'Ao')
    return build


# ---------------------------------------------------------------- plaster
PLASTER = FN + r"""
float3 n=normalize(Vn);float3 an=abs(n);
bool bx=an.x>an.y;float2 u=an.z>.7?P.xy:bx?float2(P.y*(n.x>0?1:-1),-P.z):float2(P.x*(n.y>0?-1:1),-P.z);
float3 tu=an.z>.7?float3(1,0,0):bx?float3(0,n.x>0?1:-1,0):float3(n.y>0?-1:1,0,0),tv=an.z>.7?float3(0,1,0):float3(0,0,-1);
float2 q=u/100.;
float3 a=Texture2DSample(Wc,WcSampler,q/1.7).rgb,b=Texture2DSample(Tc,TcSampler,q/2.3).rgb;
float3 na=F.Nm(Texture2DSample(Wn,WnSampler,q/1.7)),nb=F.Nm(Texture2DSample(Tn,TnSampler,q/2.3));
float ra=Texture2DSample(Wa,WaSampler,q/1.7).y,rb=Texture2DSample(Ta,TaSampler,q/2.3).y;
float mid=F.B(q*1.1+PR*9),big=F.B(q*.23+PR*31),fine=F.B(q*5.);
float run=F.N(float2(u.x/9.,u.y/170.+PR*7))*F.N(float2(u.x/31.+4,u.y/420.));      // rain streaks
float low=saturate(1-(P.z-10)/lerp(60,210,mid));                                      // rising damp
float old=saturate(smoothstep(.62,.36,big)*.5+low*.9+run*.7-.12)*WEAR;
float3 dye=TINT;
float3 base=lerp(1,a/max(dot(a,float3(.3,.59,.11)),.05),.5)*lerp(.86,1.1,mid)*dye*lerp(.92,1.06,PR);
float lb=dot(b,float3(.3,.59,.11));float3 aged=dye*lerp(.42,1.,saturate(lb*1.9))*float3(.93,.92,.86);
float3 c=lerp(base,aged,old);c=lerp(c,c*float3(.74,.75,.66),low*.65*WEAR);c*=lerp(1.,.8,run*WEAR);
float3 nt=normalize(lerp(na,nb,old));float ro=lerp(ra,rb,old);
// where it has come away: the rubble under it, a broken lip round each patch
float gone=smoothstep(.66,.7,big*.62+fine*.2+low*.13+.06)*FALL;
float lip=smoothstep(.63,.66,big*.62+fine*.2+low*.13+.06)*FALL-gone;
float2 s=u/151.;float3 sc=Texture2DSample(Sc,ScSampler,s).rgb;float sg=dot(sc,float3(.3,.59,.11));sc=lerp(sg,sc,.45)*float3(.86,.86,.88);
float3 sn=F.Nm(Texture2DSample(Sn,SnSampler,s));
c=lerp(c,sc*.9,gone);c*=1-.35*saturate(lip);nt=normalize(lerp(nt,sn,gone));ro=lerp(ro,.85,gone);
Nr=normalize(tu*nt.x+tv*nt.y+n*nt.z);Ro=saturate(max(ro,.55));Ao=1-.25*lip;
return saturate(c);
"""


def plaster(tint, wear, fall):
    def build(m):
        code = PLASTER.replace('WEAR', str(wear)).replace('FALL', str(fall)).replace('TINT', 'Tin.rgb')
        ins = {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom), 'Tin': vector(m, 'Tint', tint)}
        ins.update(photos(m, 'painted_plaster_wall', 'worn_mossy_plasterwall'))
        ins['Sc'] = tobj(m, photo('rustic_stone_wall', 'diff')); ins['Sn'] = tobj(m, photo('rustic_stone_wall', 'nor_dx'), ST.SAMPLERTYPE_NORMAL)
        c = custom(m, code, ins, extra=(('Nr', F3), ('Ro', F1), ('Ao', F1))); look(m, c, 'Ro', 'Nr', 'Ao', .25)
    return build


# ---------------------------------------------------------------- painted boards (doors, shutters, window boxes, stalls)
PAINT = FN + r"""
float3 n=normalize(Vn);float3 an=abs(n);bool bx=an.x>an.y,top=an.z>.7;
float2 u=top?P.yx:bx?float2(P.y,P.z):float2(P.x,P.z);float3 tu=top?float3(0,1,0):bx?float3(0,1,0):float3(1,0,0);
float w=10.5,k=floor(u.x/w),f=frac(u.x/w);float r=F.H(float2(k,floor(PR*97)));
float seam=smoothstep(.045,.015,min(f,1-f));float grain=F.B(float2(u.x*1.9+r*40,u.y*.055+r*9)),fine=F.B(float2(u.x*6.,u.y*.16+r*5));
float chip=smoothstep(.60,.67,F.B(u/float2(5.,17.)+r*13+PR*7)*.72+grain*.28+seam*.12);
float3 dye=Tin.rgb*lerp(.78,1.1,r)*lerp(.80,1.1,grain)*lerp(.9,1.05,fine);
float3 wood=lerp(float3(.13,.095,.065),float3(.27,.21,.15),grain)*lerp(.7,1.1,fine);
float3 c=lerp(dye,wood,chip);c*=lerp(1,.28,seam);
float bend=(smoothstep(.12,0,f)-smoothstep(.88,1,f))*-.45;Nr=normalize(n+tu*(bend+(fine-.5)*.25+(grain-.5)*.2));Ro=lerp(.52,.82,chip)+(fine-.5)*.12;return saturate(c);
"""


def paint(m):
    c = custom(m, PAINT, {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom), 'Tin': vector(m, 'Tint', (.3, .4, .5, 1))}, extra=(('Nr', F3), ('Ro', F1))); look(m, c, 'Ro', 'Nr', None, .4)


# ---------------------------------------------------------------- roofs
ROOF = FN + r"""
float3 n=normalize(Vn);float3 an=abs(n);
bool bx=an.x>an.y;float s=max(length(n.xy),.2);
// along the eaves, and down the slope (true length down it, so the courses keep their size at any pitch)
float2 u=bx?float2(P.y*(n.x>0?1:-1),-P.z/s):float2(P.x*(n.y>0?-1:1),-P.z/s);
if(an.z>.97)u=P.xy;
float3 tu=bx?float3(0,n.x>0?1:-1,0):float3(n.y>0?-1:1,0,0),tv=normalize(cross(n,tu));if(tv.z>0)tv=-tv;
float2 q=u/SIZE;
float3 c=Texture2DSample(Wc,WcSampler,q).rgb;float3 nt=F.Nm(Texture2DSample(Wn,WnSampler,q));float3 arm=Texture2DSample(Wa,WaSampler,q).xyz;
float g=dot(c,float3(.3,.59,.11));c=lerp(g,c,SAT)*TINT;
float big=F.B(u/430.+PR*17),mid=F.B(u/70.),one=F.H(floor(u/float2(23,29)));
c*=lerp(.72,1.22,big)*lerp(.86,1.12,one)*lerp(.9,1.08,PR);
float mo=smoothstep(.5,.72,mid*.55+big*.45+(1-arm.x)*.2)*MOSS;c=lerp(c,float3(.085,.1,.035)*(.55+mid),mo*.8);
Nr=normalize(tu*nt.x*1.2+tv*nt.y*1.2+n*nt.z);Ro=saturate(lerp(arm.y,.92,mo));Ao=arm.x;
return c;
"""


def roof(tex, size, tint, sat, moss):
    def build(m):
        code = ROOF.replace('SIZE', str(size)).replace('SAT', str(sat)).replace('MOSS', str(moss)).replace('TINT', 'Tin.rgb')
        ins = {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom), 'Tin': vector(m, 'Tint', tint)}; ins.update(photos(m, tex))
        c = custom(m, code, ins, extra=(('Nr', F3), ('Ro', F1), ('Ao', F1))); look(m, c, 'Ro', 'Nr', 'Ao')
    return build


# ---------------------------------------------------------------- windows
GLASS = FN + r"""
float3 n=normalize(Vn);bool bx=abs(n.x)>abs(n.y);float2 u=bx?float2(P.y,P.z):float2(P.x,P.z);
float3 tu=bx?float3(0,1,0):float3(1,0,0);
float2 d=float2(u.x*1.35+u.y,u.x*1.35-u.y)/13.;float2 id=floor(d),f=abs(frac(d)-.5);
float came=smoothstep(.43,.455,max(f.x,f.y));
float r=F.H(id+PR*50),r2=F.H(id*1.7+3+PR*50);
Nr=normalize(n+(1-came)*(tu*(r-.5)*.10+float3(0,0,1)*(r2-.5)*.10));Ro=lerp(.08+.1*r,.5,came);
float lit=step(.62,PR)*(1-Day);float3 room=float3(1.,.5,.16)*(.5+.5*F.N(u/38.+PR*20));
Em=(1-came)*room*lit*.55*lerp(.8,1.1,r);
return lerp(lerp(float3(.018,.026,.03),float3(.035,.045,.04),r),float3(.03,.03,.032),came);
"""


def glass(m):
    c = custom(m, GLASS, {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom), 'Day': par(m, 'Day')}, extra=(('Nr', F3), ('Ro', F1), ('Em', F3)))
    look(m, c, 'Ro', 'Nr', None, .6); out(c, P.MP_EMISSIVE_COLOR, 'Em')


# ---------------------------------------------------------------- the land far off, and its trees
LAND = FN + r"""
float3 n=normalize(Vn);float h=P.z,s=1-n.z;
float a=F.B(P.xy/2600.),b=F.B(P.xy/420.),c=F.B(P.xy/95.);
float2 g=P.xy/1500.+a*.6;float2 id=floor(g),e=abs(frac(g)-.5);float r=F.H(id);
float hedge=smoothstep(.45,.485,max(e.x,e.y));
float3 grass=lerp(float3(.065,.105,.03),float3(.14,.165,.055),a)*lerp(.8,1.15,b);
float3 field=r<.28?float3(.25,.215,.085):r<.52?float3(.10,.155,.045):r<.66?float3(.17,.12,.07):grass;
float tilled=smoothstep(.09,.03,s)*smoothstep(2800,1500,h)*smoothstep(120,320,h);
float3 col=lerp(lerp(grass,field,tilled*.75),float3(.03,.052,.018),hedge*tilled);
float w=smoothstep(.50,.58,F.B(P.xy/3400.+9.))*smoothstep(.42,.2,s)*smoothstep(7000,4600,h);col=lerp(col,float3(.032,.056,.02)*(.6+.9*c),w);
float2 u=abs(n.x)>abs(n.y)?P.yz:P.xz;float st=F.B(float2(u.x/900.,u.y/150.)),cr=F.B(u/float2(150,420)),fi=F.B(u/float2(45,90));
float3 rock=lerp(float3(.19,.18,.165),float3(.40,.375,.33),st)*lerp(.5,1.18,cr)*lerp(.8,1.12,fi);
float k=smoothstep(.10,.24,s+(b-.5)*.24+saturate((h-7500)/9000)*.3);col=lerp(col,rock,k);
col=lerp(float3(.34,.30,.22),col,smoothstep(20,150,h+b*80));
Nr=normalize(n+k*float3(cr-.5,fi-.5,(st-.5)*.6)*1.1+float3(b-.5,c-.5,0)*.3);
return col;
"""


def land(m):
    c = custom(m, LAND, {'P': wp(m), 'Vn': nrm(m)}, extra=(('Nr', F3),)); look(m, c, None, 'Nr', None, .15); out(const(m, .95), P.MP_ROUGHNESS)


FARLEAF = FN + r"""
float3 n=normalize(Vn);float c=F.B((P.xy+P.z*.7)/60.)*.55+F.B(float2(P.x+P.y*.6,P.z*1.3-P.y*.5)/17.)*.6;
return lerp(float3(.045,.085,.022),float3(.13,.16,.045),PR)*lerp(.38,1.15,saturate(n.z*.55+.5))*lerp(.25,1.45,smoothstep(.25,.85,c));
"""


def far_leaf(m):
    c = custom(m, FARLEAF, {'P': wp(m), 'Vn': nrm(m), 'PR': node(m, unreal.MaterialExpressionPerInstanceRandom)}); look(m, c, None, None, None, .1); out(const(m, .9), P.MP_ROUGHNESS); m.set_editor_property('tangent_space_normal', True)


# ---------------------------------------------------------------- the sky
SKY = r"""
float3 d=normalize(P-Cam);float az=atan2(d.y,d.x)/6.2831853;
float u=frac(SunU+az-SunYaw/360.);float v=saturate(acos(clamp(d.z,-1,1))/3.14159265);
v=min(v,.497);   // under the horizon: its own colour held (the photo's ground is a made-up mirror)
float3 c=min(Texture2DSampleLevel(Sky,SkySampler,float2(u,v),0).rgb,float3(14,14,14));
float e=saturate(1-abs(d.z)*9);float3 hz=Haze.rgb;c=lerp(c*Exposure,hz,e*e*HazeA);
return c*Tint.rgb;
"""


def sky_dome(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    t = node(m, unreal.MaterialExpressionTextureObjectParameter, parameter_name='Sky', texture=sky('kloppenheim_06_puresky'), sampler_type=ST.SAMPLERTYPE_LINEAR_COLOR)
    c = custom(m, SKY, {'P': wp(m), 'Cam': cam(m), 'Sky': t, 'SunU': scalar(m, 'SunU', .6118), 'SunYaw': scalar(m, 'SunYaw', 140.), 'Exposure': scalar(m, 'Exposure', .5),
                        'Haze': vector(m, 'Haze', (.42, .36, .36, 1)), 'HazeA': scalar(m, 'HazeAmount', .55), 'Tint': vector(m, 'SkyTint', (1, 1, 1, 1))})
    out(c, P.MP_EMISSIVE_COLOR)
    sky('kloofendal_48d_partly_cloudy_puresky')


# ---------------------------------------------------------------- the sea
# Six long-crested waves summed (deep-water speeds), gentle: this is a harbour. Heights in cm.
WAVES = r'''
struct Wv
{
    float3 S(float2 p,float t,float lod)   // height, and its slope in x and y
    {
        float3 r=0;
        const float4 W[6]={float4(.92,.39,1150,3.4),float4(.74,-.67,730,2.3),float4(.28,.96,430,1.5),float4(-.55,.83,260,.95),float4(.98,.2,165,.6),float4(.1,-.99,105,.38)};
        for(int i=0;i<6;i++){float k=6.2831853/W[i].z;float w=sqrt(981*k);float a=W[i].w*saturate(1-lod*(6-i)*0+0);float ph=dot(W[i].xy,p)*k-w*t+i*1.7;
            float s=sin(ph),c=cos(ph);r.x+=a*(s+.18*cos(2*ph));r.yz+=W[i].xy*a*k*(c-.36*sin(2*ph));}
        return r;
    }
};
Wv G;
'''
SEA_WPO = WAVES + r"""
float d=length(P.xy-Cam.xy);float near=saturate(1-(d-5500)/3500.);
return float3(0,0,G.S(P.xy,T,0).x*near);
"""
SEA = FN + WAVES + r"""
float2 p=P.xy;float d=length(P-Cam);
float gust=F.B(p/1500.+T*.02),gust2=F.B(p/5200.-T*.008);float wind=lerp(.5,1.35,smoothstep(.3,.7,gust))*lerp(.7,1.2,gust2);
float2 sl=G.S(p,T,0).yz*lerp(1,.25,saturate(d/30000.));
// fine water: three scales of the tiling normal drifting apart, each turned so no lattice shows, fading as they fall under a pixel
float2x2 r1=float2x2(.8,.6,-.6,.8),r2=float2x2(.31,.95,-.95,.31);
float2 a=Texture2DSample(Nm,NmSampler,p/310.+T*float2(.028,.017)).xy*2-1;
float2 b=Texture2DSample(Nm,NmSampler,mul(p,r1)/790.+T*float2(-.013,.016)).xy*2-1;
float2 c=Texture2DSample(Nm,NmSampler,mul(p,r2)/2900.+T*float2(.006,.004)).xy*2-1;
float2 e=Texture2DSample(Nm,NmSampler,mul(p,r1)/11300.+T*float2(-.002,.0016)).xy*2-1;
sl+=(a*.2*saturate(1-d/6000.)+b*.2*saturate(1.1-d/22000.)+c*.17+e*.1)*wind;
float3 n=normalize(float3(-sl,1));
// foam: where it laps on stone and timber, and thin streaks left on the back of the gusts
float2 fu=p/170.+sl*.4;float f1=Texture2DSample(Fm,FmSampler,fu+T*float2(.012,.007)).r,f2=Texture2DSample(Fm,FmSampler,mul(fu,r1)*.57-T*float2(.009,.012)).r;
float lace=saturate(f1*f2*3.2);
float gap=max(Behind-Here,0);float lap=22+16*sin(T*1.1+F.N(p/130.)*9);float edge=saturate(1-gap/lap);
float foam=saturate(edge*edge*.75*(.35+lace)+edge*lace*.7);
foam=max(foam,lace*smoothstep(.62,.85,gust)*.10*saturate(1-d/9000.));
Fo=foam;Nr=n;Ro=lerp(lerp(.045,.13,saturate(d/26000.))+.03*wind,.6,foam);
return lerp(float3(.0,.0,.0),float3(.62,.66,.66),foam);
"""


def sea(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_OPAQUE); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    m.set_editor_property('two_sided', False); m.set_editor_property('tangent_space_normal', False); m.set_editor_property('refraction_method', unreal.RefractionMode.RM_INDEX_OF_REFRACTION)
    time = node(m, unreal.MaterialExpressionTime)
    w = custom(m, SEA_WPO, {'P': node(m, unreal.MaterialExpressionWorldPosition, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), 'Cam': cam(m), 'T': time})
    out(w, P.MP_WORLD_POSITION_OFFSET)
    c = custom(m, SEA, {'P': wp(m), 'Cam': cam(m), 'T': time, 'Nm': tobj(m, unreal.load_asset(WATER + '/T_Water_TilingNormal_Waves_02'), ST.SAMPLERTYPE_NORMAL), 'Fm': tobj(m, unreal.load_asset(WATER + '/T_WaterFlow_01_Foam_Tiled')),
                        'Behind': node(m, unreal.MaterialExpressionSceneDepthWithoutWater), 'Here': node(m, unreal.MaterialExpressionPixelDepth)}, extra=(('Nr', F3), ('Ro', F1), ('Fo', F1)))
    out(c, P.MP_BASE_COLOR); out(c, P.MP_NORMAL, 'Nr'); out(c, P.MP_ROUGHNESS, 'Ro'); out(const(m, .5), P.MP_SPECULAR); out(c, P.MP_OPACITY, 'Fo'); out(const(m, 1.05), P.MP_REFRACTION)
    s = node(m, unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
    names = [str(x) for x in LIB.get_material_expression_input_names(s)]; unreal.log(f'CHUCK_WD_SLW {names}')
    pin = lambda k: next(x for x in names if k in x.lower().replace(' ', ''))
    rgb = lambda e: (lambda k: (link(e, k, ''), k)[1])(node(m, unreal.MaterialExpressionComponentMask, r=True, g=True, b=True, a=False))
    link(rgb(par(m, 'SeaScatter')), s, pin('scattering')); link(rgb(par(m, 'SeaAbsorb')), s, pin('absorption')); link(const(m, .3), s, pin('phase'))


material('M_WdStone', stone('rustic_stone_wall', 151., 'cobblestone_floor_08', 215., (.82, .84, .88), (.74, .76, .79), .42, .7, 1., .8))
material('M_WdStoneFine', stone('white_sandstone_blocks_02', 200., 'cobblestone_square', 130., (.80, .755, .68), (.80, .77, .71), .8, .8, .6, .3))
material('M_WdPlaster', plaster((.6, .55, .45, 1), 1., 1.))
material('M_WdPlasterFine', plaster((.72, .65, .52, 1), .38, 0.))
material('M_WdRoof', roof('roof_slates_03', 300., (.78, .83, .95, 1), .8, .8))
material('M_WdRoofTile', roof('clay_roof_tiles_03', 259., (1., .92, .86, 1), .85, .35))
material('M_WdShingle', roof('roof_slates_02', 300., (.72, .66, .58, 1), .8, .9))
material('M_WdGlass', glass)
material('M_WdSky', sky_dome)
material('M_WdLand', land)
material('M_WdPaint', paint)
material('M_WdFarLeaf', far_leaf)
material('M_HarborWater', sea, '/Game/Art/Materials')

for name, tint in (('Cream', (.62, .55, .40, 1)), ('Ochre', (.55, .33, .09, 1)), ('Rose', (.42, .11, .08, 1)), ('Sage', (.16, .25, .13, 1)), ('Blue', (.10, .20, .33, 1)), ('White', (.68, .66, .60, 1))):
    full = f'MI_WdPaint_{name}'
    if ONLY and full not in ONLY: continue
    mi = load(f'{DEST}/{full}') or TOOLS.create_asset(full, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    LIB.set_material_instance_parent(mi, unreal.load_asset(f'{DEST}/M_WdPaint')); LIB.set_material_instance_vector_parameter_value(mi, 'Tint', unreal.LinearColor(*tint))
    LIB.update_material_instance(mi); unreal.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)

for name, parent, tint in (('Cream', 'M_WdPlasterFine', (.74, .68, .54, 1)), ('Ochre', 'M_WdPlasterFine', (.68, .47, .22, 1)), ('Rose', 'M_WdPlasterFine', (.6, .34, .27, 1)), ('Sage', 'M_WdPlasterFine', (.4, .46, .33, 1)),
                           ('Blue', 'M_WdPlasterFine', (.36, .45, .54, 1)), ('White', 'M_WdPlasterFine', (.8, .78, .72, 1)), ('DockSand', 'M_WdPlaster', (.6, .5, .34, 1)), ('DockGrey', 'M_WdPlaster', (.47, .48, .47, 1)), ('DockRust', 'M_WdPlaster', (.52, .34, .24, 1))):
    full = f'MI_WdPlaster_{name}'
    if ONLY and full not in ONLY: continue
    mi = load(f'{DEST}/{full}') or TOOLS.create_asset(full, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    LIB.set_material_instance_parent(mi, unreal.load_asset(f'{DEST}/{parent}')); LIB.set_material_instance_vector_parameter_value(mi, 'Tint', unreal.LinearColor(*tint))
    ASSETS.save_loaded_asset(mi, only_if_is_dirty=False); unreal.log(f'CHUCK_WD_INSTANCE {full}')
unreal.log('CHUCK_WD_DONE')
