"""The cabin region's materials, leaf textures and forest kit (Claude, 2026-12-13; docs/regions/CABIN.md).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding
(first: Tools/make_cabin_leaves.py and Tools/build_cabin_kit.py). CHUCK_CABIN_ONLY=M_CabinSurface[,...] rebuilds only those
materials; CHUCK_CABIN_MESHES=0 skips the kit, CHUCK_CABIN_MESH_ONLY=SM_CabinOldFir[,...] imports only those.

  M_CabinSurface  opaque: everything built in CabinBuild.cpp and CabinRoom.cpp. Vertex alpha picks the surface, kind =
                  round((A*255-10)/17), vertex RGB tints it, UVs are metres with V along the grain:
                    0 painted T1-11 siding (a groove every 8 in, weathered)   8 plain paint, plastic
                    1 worn wood (beams, decks, trim)                          9 cloth
                    2 wood-grain wall panelling, dark grooves                10 glow (emissive)
                    3 plywood ceiling                                        11 composition shingles, mossy
                    4 terracotta tile, 12 in                                 12 patchwork quilt
                    5 carpet                                                 13 metal, worn
                    6 laminate floor planks                                  14 artificial turf
                    7 speckled counter laminate
  M_CabinBark     Douglas fir bark (the CC0 tree_bark_03 photo, greyed), vertex R moss, B burnt, A under 1 lichen, under .3 raw wood.
  M_CabinNeedle, M_CabinLeaves   two-sided foliage on the painted leaves; vertex R shade, B up the leaf (the wind).
  M_CabinGround   red-brown needle litter (the CC0 forest_ground_04 photo); vertex R moss, G trodden.
  M_CabinSky      unlit dome: a clear moonless night, the Milky Way, stars that do not shimmer.
  M_CabinClear    translucent: window glass and screens (vertex colour, alpha the opacity).
  M_CabinCurtain  two-sided cloth that lets the lamps through; vertex colour its dye, UV its folds' weave.
  M_CabinGlow     unlit Color * Bright (the mushroom lights' caps).   M_CabinLava  the lava lamp's glass.
"""
import hashlib
import json
import os
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'SourceAssets/Setting/Cabin'
DEST = '/Game/Art/Cabin'; NATURE = '/Game/Art/ChultNature'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)
ONLY = [n.strip() for n in os.environ.get('CHUCK_CABIN_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1; F2 = unreal.CustomMaterialOutputType.CMOT_FLOAT2; F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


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
    build(mat); LIB.recompile_material(mat); ASSETS.save_loaded_asset(mat, only_if_is_dirty=False); unreal.log(f'CHUCK_CABIN_MATERIAL {name}')


def texture(name):
    if ASSETS.does_asset_exist(f'{DEST}/{name}') and not os.environ.get('CHUCK_CABIN_REIMPORT'): return unreal.load_asset(f'{DEST}/{name}')
    t = unreal.AssetImportTask(); t.filename = str(SRC / f'{name}.png'); t.destination_path = DEST; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False
    TOOLS.import_asset_tasks([t]); tex = unreal.load_asset(f'{DEST}/{name}'); tex.set_editor_property('srgb', True); tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); return tex


def vc(m): return node(m, unreal.MaterialExpressionVertexColor)
def uv(m): return node(m, unreal.MaterialExpressionTextureCoordinate)
def wp(m):   # from the owner's origin: 56 km out, the world's own position has only half a centimetre of precision left
    s = node(m, unreal.MaterialExpressionSubtract); link(node(m, unreal.MaterialExpressionWorldPosition), s, 'A'); link(node(m, unreal.MaterialExpressionActorPositionWS), s, 'B'); return s
def time(m): return node(m, unreal.MaterialExpressionTime)
def tobj(m, path, kind=ST.SAMPLERTYPE_COLOR): return node(m, unreal.MaterialExpressionTextureObject, texture=path if not isinstance(path, str) else unreal.load_asset(path), sampler_type=kind)


NOISE = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
    // a groove of half width w at distance d, never thinner than the pixel (fades instead of shimmering)
    float G(float d,float w,float px){return saturate((w+px*.5-d)/max(px,1e-5))*saturate(w*2./max(px,w*2.));}
    // the grain of sawn wood: long fibres along V, arches where the rings break the face
    float W(float2 u,float s){float q=u.x*7.+N(float2(u.x*2.+s,u.y*.55))*3.2;float ring=abs(frac(q+N(float2(u.x*9.,u.y*1.4+s))*.35)-.5)*2.;
        return lerp(.72,1.,smoothstep(.05,.75,ring))*lerp(.84,1.,N(float2(u.x*190.,u.y*5.+s)))*lerp(.92,1.04,N(float2(u.x*55.,u.y*1.7)));}
};
Fn F;
'''

SURFACE = NOISE + r'''
float kind=round((VA*255.-10.)/17.);float3 tint=VC.rgb;float2 u=UV;float2 fw=max(fwidth(u),1e-5);
float3 base=tint,glow=0;float rough=.7,metal=0;float2 bend=0;float pers=F.B(P.xy/37.+P.z/29.);
if(kind<.5){ // the siding: rough-sawn, a groove every 8 inches, blue paint gone chalky, pale and greenish in patches and streaks
 float gx=frac(u.x/.2032)-.5;float d=(.5-abs(gx))*.2032;float g=F.G(d,.0048,fw.x);
 float grain=F.N(float2(u.x*260.,u.y*9.))*.5+F.N(float2(u.x*90.,u.y*3.))*.5;
 base=tint*lerp(.86,1.08,grain)*lerp(.9,1.06,F.H(float2(floor(u.x/.2032),3.)));
 float worn=smoothstep(.56,.74,F.B(float2(u.x*3.1,u.y*1.05))*.75+grain*.25)*Worn;base=lerp(base,float3(.40,.42,.33),worn*.55);
 float run=smoothstep(.55,.8,F.N(float2(u.x*22.,u.y*.8)))*saturate(.9-u.y*.35);base=lerp(base,base*float3(.72,.76,.62),run*.6*Worn);
 base=lerp(base,base*float3(.55,.6,.5),saturate(.25-u.y)*1.6*Worn);
 base*=1.-.78*g;bend.x=(gx>0?1.:-1.)*F.G(abs(d-.0075),.004,fw.x)*.5;rough=.82;}
else if(kind<1.5){ // worn wood
 float w=F.W(u,tint.r*7.);base=tint*w;float crack=F.G(abs(F.N(float2(u.x*14.,u.y*.7))-.5)*.06,.0007,fw.x);base*=1.-.6*crack;
 base*=lerp(.78,1.06,F.B(u*float2(5.,1.6)));rough=.78;bend.x=(w-.85)*.5;}
else if(kind<2.5){ // the panelling: printed grain, dark V grooves at the sheet's uneven spacing (4 ft repeat)
 float x=frac(u.x/1.2192)*1.2192;float d=1.;const float gs[9]={0.,.102,.254,.406,.508,.66,.813,.965,1.117};
 float id=0;[unroll]for(int i=0;i<9;++i){float e=abs(x-gs[i]);d=min(d,e);id+=step(gs[i],x);}
 d=min(d,1.2192-x);float s=F.H(float2(id,floor(u.x/1.2192)));
 float q=F.N(float2(u.x*3.+s*9.,u.y*.5+s*5.))*5.+u.x*9.;float ring=abs(frac(q)-.5)*2.;
 float g=F.G(d,.0032,fw.x);
 base=tint*lerp(.6,1.06,smoothstep(.0,.6,ring))*lerp(.8,1.05,F.N(float2(u.x*170.,u.y*6.)))*lerp(.86,1.1,s);
 base*=1.-.9*g;rough=lerp(.42,.8,g);bend.x=g*.2;}
else if(kind<3.5){ // plywood: wild rotary-cut grain, sheet joints
 float wild=fmod(abs(floor(u.x/1.2192)),3.)*.5;float q=F.B(float2(u.x*lerp(4.,6.5,wild),u.y*lerp(.8,1.7,wild)))*lerp(16.,30.,wild)+F.N(float2(u.x*16.,u.y*lerp(2.5,7.,wild)))*2.4+F.N(float2(u.x*48.,u.y*lerp(6.,20.,wild)))*.7;float ring=abs(frac(q)-.5)*2.;   // (the sheet's column says how wild: 0 plain, 1, 2 flames)
 float2 j=abs(frac(u/float2(1.2192,2.4384)+.5)-.5)*float2(1.2192,2.4384);
 base=tint*lerp(float3(1,1,1)*lerp(.88,.7,wild),lerp(1.04,1.1,wild),smoothstep(.05,.8,ring))*lerp(.88,1.04,F.N(float2(u.x*150.,u.y*9.)))*lerp(.8,1.08,F.B(u*1.1));
 base*=1.-.6*max(F.G(j.x,.0012,fw.x),F.G(j.y,.0012,fw.y));rough=.62;}
else if(kind<4.5){ // terracotta, 12 in, grey grout, each tile its own fire, smudged
 float2 q=u/.3048;float2 id=floor(q),f=abs(frac(q)-.5);float d=(.5-max(f.x,f.y))*.3048;float g=F.G(d,.0042,max(fw.x,fw.y));float h=F.H(id+3.);
 base=tint*lerp(.82,1.12,h)*lerp(.82,1.1,F.B(u*6.+h*20.))*lerp(.8,1.,smoothstep(.0,.02,d));base=lerp(base,base*.45,smoothstep(.62,.85,F.B(u*3.3+9.))*Soot);
 base=lerp(base,float3(.2,.195,.185),g);rough=lerp(.5,.9,g);bend=(frac(q)-.5)*F.G(abs(d-.007),.004,fw.x)*1.2;}
else if(kind<5.5){ // carpet: short pile, trodden and mottled
 base=tint*lerp(.62,1.12,F.N(u*95.)*.5+F.N(u*41.)*.5)*lerp(.72,1.1,F.B(u*2.1));rough=.97;bend=float2(F.N(u*80.)-.5,F.N(u*80.+9.)-.5)*.5;}
else if(kind<6.5){ // laminate floor: strips along V
 float c=floor(u.x/.095);float2 f=float2(frac(u.x/.095)*.095,0);float v=u.y/.92+F.H(float2(c,1.))*7.;float r=floor(v);float h=F.H(float2(c,r));
 float d=min(min(f.x,.095-f.x),min(frac(v),1.-frac(v))*.92);base=tint*lerp(.72,1.15,h)*F.W(float2(u.x*1.6+h*9.,u.y*.8+h*4.),h*9.)*(1.-.6*F.G(d,.0012,fw.x));rough=.4;}
else if(kind<7.5){ // the counter's cream laminate: worm-trail speckle
 float a=abs(F.N(u*62.)-.5)+abs(F.N(u*97.+4.)-.5)*.6;base=tint*lerp(.6,1.08,smoothstep(.02,.22,a))*lerp(.86,1.05,F.B(u*21.));rough=.28;}
else if(kind<8.5){base=tint*lerp(.9,1.04,pers);rough=.48;}
else if(kind<9.5){ // cloth
 float2 w=abs(frac(u*260.)-.5);base=tint*lerp(.8,1.05,saturate(w.x+w.y)*saturate(1.-fw.x*200.)+.45*saturate(fw.x*200.))*lerp(.82,1.05,F.B(u*9.));rough=.95;}
else if(kind<10.5){base=tint*.3;rough=.35;glow=tint*Glow;}
else if(kind<11.5){ // shingles: 5 in courses down the slope, tabs; moss in cushions, thickest along the eaves and in the courses' shade
 float r=floor(u.y/.127);float2 f=float2(frac(u.x/.305+.5*fmod(r,2.)+F.H(float2(r,2.))*.2),frac(u.y/.127));float h=F.H(float2(floor(u.x/.305+.5*fmod(r,2.)+F.H(float2(r,2.))*.2),r));
 base=tint*lerp(.75,1.15,h)*lerp(.8,1.1,F.N(u*140.))*(1.-.65*F.G((1.-f.y)*.127,.006,fw.y))*(1.-.5*F.G(min(f.x,1.-f.x)*.305,.003,fw.x));
 float m=smoothstep(.47,.6,F.B(u*float2(1.7,2.6))*.7+F.N(u*9.)*.3+VC.g*.0);base=lerp(base,float3(.115,.135,.028)*lerp(.6,1.3,F.N(u*70.)),m);rough=.95;bend=m*(float2(F.N(u*33.),F.N(u*33.+5.))-.5);}
else if(kind<12.5){ // the quilt: patches of plaid, blue, slate, cream
 float2 q=u/.17;float2 id=floor(q),f=frac(q);float h=F.H(id+11.);float3 c=h<.3?float3(.055,.085,.16):h<.55?float3(.13,.19,.27):h<.8?float3(.5,.46,.36):float3(.22,.27,.27);
 float3 c2=h<.55?float3(.42,.4,.33):float3(.1,.14,.22);float2 s=smoothstep(.3,.34,abs(frac(f*2.5)-.5));if(F.H(id+5.)>.35)c=lerp(c,c2,(1.-s.x)*.45+(1.-s.y)*.45);
 float e=min(min(f.x,1.-f.x),min(f.y,1.-f.y));base=c*lerp(.6,1.,smoothstep(.0,.07,e))*lerp(.88,1.05,F.N(u*200.));bend=(f-.5)*smoothstep(.12,.0,e)*.8;rough=.95;}
else if(kind<13.5){float w=Rust*step(.09,tint.r)*step(tint.b,tint.r*1.2)*step(tint.r,.44)*.8;float r=smoothstep(.6,.78,F.B(P.xy/6.+P.z/5.))*w;base=lerp(tint*lerp(.85,1.1,pers),float3(.12,.055,.025),r);metal=lerp(.85,.1,r);rough=lerp(.42,.85,max(r,pers*.5));}
else{ // turf
 base=tint*lerp(.45,1.25,F.N(u*float2(170.,120.))*.6+F.N(u*60.)*.4);base=lerp(base,float3(.11,.06,.035),smoothstep(.66,.74,F.N(u*31.)*.6+F.B(u*4.)*.4));rough=.9;bend=float2(F.N(u*150.)-.5,F.N(u*150.+3.)-.5);}
Base=base;Rough=saturate(rough);Metal=metal;Glow3=glow;
// (2026-12-15, the activation) the user's two star projectors on the room: the white sphere's nebula (blue, violet, magenta) and
// laser stars, the black dome's aurora ribbons (red, green, blue); cast from where each stands (PA, PB, the cabin's local cm), lighting
// what faces it, falling off with distance, taken up by the surface's own colour. Show 0 (MPC_CabinShow) costs nothing.
if(Show>.001){
 float3 acc=0;
 [unroll]for(int k=0;k<2;++k){float3 o=k==0?PA.xyz:PB.xyz;float3 d=P-o;float r=max(length(d),1.);d/=r;
  float face=saturate(dot(normalize(Nw),-d)*1.3+.2);float fall=saturate(320./max(r,60.));fall*=fall;
  float2 q=d.xy/(abs(d.z)+.32);float tt=T*(k==0?.03:-.024);float cs=cos(tt),sn=sin(tt);q=float2(q.x*cs-q.y*sn,q.x*sn+q.y*cs);
  float3 c;
  if(k==0){float n=F.B(q*1.3+float2(T*.011,0.))+F.B(q*2.9-T*.009)*.5;
   c=lerp(float3(.1,.09,.95),float3(.8,.07,.72),smoothstep(.45,.95,n))*smoothstep(.3,.95,n)*1.2;
   float2 g=q*21.;float2 id=floor(g);float hs=F.H(id);float2 o2=float2(F.H(id+3.7),F.H(id+9.1))-.5;float dd=length(frac(g)-.5-o2*.6);
   c+=step(.5,hs)*smoothstep(.08,.015,dd)*(.55+.45*sin(T*2.3+hs*40.))*(hs>.88?float3(.25,1.,.35):float3(.25,.35,1.))*3.;}
  else{float w=sin(q.x*2.4+F.N(q*1.2+T*.06)*4.+T*.32);float band=pow(saturate(1.-abs(w)),3.)*smoothstep(.15,.7,F.N(q*float2(.6,1.8)+T*.045));
   float hue=frac(q.y*.11+T*.017+F.N(q*.5)*.35);float3 tie=saturate(abs(frac(hue+float3(0.,.333,.667))*6.-3.)-1.);
   c=tie*band*1.25;float2 g=q*29.;float2 id=floor(g);float hs=F.H(id+21.);c+=step(.82,hs)*smoothstep(.09,.02,length(frac(g)-.5))*float3(.35,.45,1.)*2.;}
  acc+=c*face*fall;}
 Glow3+=acc*Show*Gain*(base*1.5+.03);}
return normalize(float3(bend,1.));
'''


SHOW_MPC = f'{DEST}/MPC_CabinShow'


def show_collection():
    """MPC_CabinShow: Show (the projectors on, 0..1), Fold (the mirror fold), Pulse (the music); ProjA, ProjB (the two projectors, cabin-local cm)."""
    mpc = unreal.load_asset(SHOW_MPC) if ASSETS.does_asset_exist(SHOW_MPC) else TOOLS.create_asset('MPC_CabinShow', DEST, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    want_s = ['Show', 'Fold', 'Pulse']; want_v = ['ProjA', 'ProjB']
    if [str(x.get_editor_property('parameter_name')) for x in mpc.get_editor_property('scalar_parameters')] != want_s:
        ps = []
        for n in want_s: x = unreal.CollectionScalarParameter(); x.set_editor_property('parameter_name', n); x.set_editor_property('default_value', 0.); ps.append(x)
        mpc.set_editor_property('scalar_parameters', ps)
    if [str(x.get_editor_property('parameter_name')) for x in mpc.get_editor_property('vector_parameters')] != want_v:
        pv = []
        for n in want_v: x = unreal.CollectionVectorParameter(); x.set_editor_property('parameter_name', n); x.set_editor_property('default_value', unreal.LinearColor(0, 0, -1.0e6, 0)); pv.append(x)
        mpc.set_editor_property('vector_parameters', pv)
    ASSETS.save_loaded_asset(mpc, only_if_is_dirty=False); return mpc


def mpcp(m, name):
    return node(m, unreal.MaterialExpressionCollectionParameter, collection=show_collection(), parameter_name=name)


def surface(m):
    m.set_editor_property('used_with_instanced_static_meshes', True); v = vc(m)
    c = custom(m, SURFACE, {'VC': v, 'VA': (v, 'A'), 'UV': uv(m), 'P': wp(m), 'Glow': scalar(m, 'Glow', 6.), 'Worn': scalar(m, 'Worn', 1.), 'Soot': scalar(m, 'Soot', .5), 'Rust': scalar(m, 'Rust', .5),
                            'Show': mpcp(m, 'Show'), 'PA': mpcp(m, 'ProjA'), 'PB': mpcp(m, 'ProjB'), 'Nw': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': time(m), 'Gain': scalar(m, 'ShowGain', 2.4)},
               extra=[('Base', F3), ('Rough', F1), ('Metal', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR, 'Base'); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_METALLIC, 'Metal'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3'); out(c, P.MP_NORMAL); out(const(m, .35), P.MP_SPECULAR)


BARK = NOISE + r'''
float2 q=UV*float2(.55,.5);float3 d=Texture2DSample(D,DSampler,q).rgb;float l=dot(d,float3(.3,.55,.15));
float3 c=lerp(float3(l,l,l),d,.45)*float3(.62,.52,.46)*lerp(.75,1.2,VC.g);
float m=smoothstep(.42,.74,VC.r*.75+F.B(P.xy/21.+P.z/34.)*.5)*(1.-VC.b);c=lerp(c,lerp(float3(.075,.095,.018),float3(.15,.165,.032),F.N(P.xy/13.+P.z/17.))*lerp(.5,1.35,F.N(P.xy/1.9+P.z/2.3)),m*.94);
float li=saturate((1.-VA)*1.67)*smoothstep(.5,.62,F.N(P.xy/6.+P.z/4.5)*.7+F.N(P.xy/1.7+P.z/1.3)*.3+.2*saturate((1.-VA)*1.67))*(1.-m);c=lerp(c,float3(.4,.43,.38)*lerp(.75,1.15,F.N(P.xy/2.3+P.z/1.9)),li*.9);
float wd=smoothstep(.32,.18,VA);c=lerp(c,float3(.4,.15,.06)*lerp(.7,1.25,F.N(P.xy/1.3+P.z/1.1)),wd);
c=lerp(c,float3(.006,.005,.005),smoothstep(.1,.9,VC.b));Rough=.93;
float3 n=Texture2DSample(Nm,NmSampler,q).rgb;n.xy=n.xy*2.-1.;n.z=sqrt(saturate(1.-dot(n.xy,n.xy)));Nor=normalize(float3(n.xy*1.3*(1.-m*.6),n.z));
return c;
'''


def bark(m):
    m.set_editor_property('used_with_instanced_static_meshes', True)
    v = vc(m); c = custom(m, BARK, {'UV': uv(m), 'VC': v, 'VA': (v, 'A'), 'P': wp(m), 'D': tobj(m, f'{NATURE}/T_tree_bark_03_diff_2k'), 'Nm': tobj(m, f'{NATURE}/T_tree_bark_03_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('Rough', F1), ('Nor', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'Nor'); out(const(m, .2), P.MP_SPECULAR)


def leafmat(tex, tint, sub, sway):
    def build(m):
        m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        m.set_editor_property('opacity_mask_clip_value', .36); m.set_editor_property('used_with_instanced_static_meshes', True); v = vc(m)
        t = node(m, unreal.MaterialExpressionTextureSample, texture=tex, sampler_type=ST.SAMPLERTYPE_COLOR)
        c = custom(m, 'float3 c=D*Tint*VC.r*lerp(.85,1.15,VC.g)*lerp(.9,1.1,Rnd);Sub=c*Subs;return c;', {'D': (t, 'RGB'), 'VC': v, 'Rnd': node(m, unreal.MaterialExpressionPerInstanceRandom),
                   'Tint': node(m, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(*tint, 1)), 'Subs': const(m, sub)}, extra=[('Sub', F3)])
        out(c, P.MP_BASE_COLOR); out(c, P.MP_SUBSURFACE_COLOR, 'Sub'); out(t, P.MP_OPACITY_MASK, 'A'); out(const(m, .62), P.MP_ROUGHNESS); out(const(m, .25), P.MP_SPECULAR)
        w = custom(m, 'float g=sin(T*.5+P.x*.0016+P.y*.0011)*.5+.5;float s=sin(T*1.7+P.x*.021+P.y*.017+P.z*.011)+.5*sin(T*3.9+P.y*.05+P.x*.04);return float3(s*.8,s*.5,s*.35)*Amp*VC.b*(.35+g);',
                   {'T': time(m), 'P': wp(m), 'VC': v, 'Amp': const(m, sway)})
        out(w, P.MP_WORLD_POSITION_OFFSET)
    return build


GROUND = NOISE + r'''
if(abs(Vn.z)<.6)P=float3(P.x+P.y,P.z,P.z);   // (the broken edge's upright cut)
float2 q=P.xy/165.;float3 a=Texture2DSample(D,DSampler,q).rgb,b=Texture2DSample(D,DSampler,q.yx*.37+.3).rgb;float l=dot(a,float3(.3,.55,.15));
float3 c=lerp(a,b,.35);c=lerp(dot(c,float3(.33,.5,.17)).xxx,c,.6)*float3(.98,.62,.47);   // (the photos' rust-red needle mat)
float2 w=P.xy/5.;float fleck=F.N(w*float2(1.,.28))*.5+F.N(w.yx*float2(1.,.28)+7.)*.5;c*=lerp(.6,1.35,fleck);
c=lerp(c,c*float3(.85,.8,.8),VC.g);
// fallen leaves, yellow and rust, a few to the metre
float2 g=P.xy/19.;float2 id=floor(g);float h=F.H(id);float2 f=frac(g)-.5-(float2(F.H(id+3.),F.H(id+9.))-.5)*.5;float an=h*40.;f=float2(f.x*cos(an)-f.y*sin(an),f.x*sin(an)+f.y*cos(an));
float leaf=step(.83,h)*smoothstep(.02,-.02,length(f*float2(1.,2.6))-.2*(1.-.3*abs(f.x)));c=lerp(c,lerp(float3(.3,.2,.035),float3(.22,.075,.02),F.H(id+5.))*lerp(.7,1.1,fleck),leaf);
float moss=smoothstep(.42,.62,VC.r*.8+F.B(P.xy/70.)*.45-.12)*(.35+.65*F.N(P.xy/9.));c=lerp(c,lerp(float3(.075,.09,.016),float3(.16,.16,.03),F.N(P.xy/31.))*lerp(.55,1.4,F.N(P.xy/1.7)),moss);
float rut=abs(VC.b*255.-128.)*2.+(F.B(P.xy/38.)-.5)*34.+(F.N(P.xy/7.)-.5)*10.;float strip=smoothstep(46.,27.,rut)*smoothstep(.36,.56,F.B(P.xy/85.+4.)+.1);   // (the strip of bright moss between the drive's ruts; b: how far from its middle)
c=lerp(c,lerp(float3(.1,.115,.016),float3(.2,.195,.028),F.N(P.xy/17.))*lerp(.6,1.35,F.N(P.xy/1.5)),strip*.92);moss=max(moss,strip);
Rough=lerp(.86,.95,moss);float3 n=Texture2DSample(Nm,NmSampler,q).rgb;n.xy=n.xy*2.-1.;Nor=normalize(float3(n.xy*1.1,1.));
return c;
'''


def ground(m):
    c = custom(m, GROUND, {'VC': vc(m), 'Vn': node(m, unreal.MaterialExpressionVertexNormalWS), 'P': wp(m), 'D': tobj(m, f'{NATURE}/T_forest_ground_04_diff_2k'), 'Nm': tobj(m, f'{NATURE}/T_forest_ground_04_nor_dx_2k', ST.SAMPLERTYPE_NORMAL)}, extra=[('Rough', F1), ('Nor', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_NORMAL, 'Nor'); out(const(m, .25), P.MP_SPECULAR)


SKY = NOISE + r'''
struct Sk
{
    // stars on a cube face's grid: at most one a cell, each a soft disc kept a pixel wide
    float3 S(float3 d,float n,float share,float size,float t)
    {
        float3 a=abs(d);float2 q;float s;if(a.x>a.y&&a.x>a.z){q=d.yz/a.x;s=d.x>0?1.:2.;}else if(a.y>a.z){q=d.xz/a.y;s=d.y>0?3.:4.;}else{q=d.xy/a.z;s=d.z>0?5.:6.;}
        float2 g=(q*.5+.5)*n;float2 id=floor(g);float2 k=id+s*271.;float h=F.H(k);if(h>share)return 0;
        float2 c=float2(F.H(k+17.),F.H(k+53.))*.7+.15;float r=length(frac(g)-c)/n*2.;float px=.0011;float m=pow(F.H(k+91.),5.);
        float rad=size*(.6+m);float i=exp(-r*r/(rad*rad+px*px))*rad*rad/(rad*rad+px*px);
        float tw=1.+.22*sin(t*(2.+4.*F.H(k+5.))+h*900.)*saturate(1.2-d.z);
        return lerp(float3(1.,.78,.58),float3(.68,.8,1.),F.H(k+29.))*i*(.35+4.*m)*tw;
    }
};
Sk K;
float3 d=-normalize(D);float el=d.z;
float3 c=lerp(float3(.0105,.0165,.03),float3(.0028,.0048,.0125),saturate(pow(max(el,0.),.55)));
// the Milky Way: a band from the cabin's front to the clearing's far side, its dark rifts, its grain of faint stars
float3 ax=normalize(float3(-.34,.83,.44));float b=dot(d,ax);float along=atan2(dot(d,normalize(cross(ax,float3(0,0,1)))),dot(d,normalize(cross(ax,cross(ax,float3(0,0,1))))));
float2 q=float2(along*2.2,b*4.);float cloud=F.B(q*1.6+3.)*.6+F.B(q*4.3)*.4;float band=exp(-b*b*17.)*smoothstep(.2,.75,cloud+.12);
float rift=smoothstep(.5,.68,F.B(q*float2(1.1,2.4)+11.))*exp(-b*b*70.);
c+=band*(1.-rift*.85)*lerp(float3(.03,.036,.058),float3(.062,.05,.052),smoothstep(.4,.8,cloud))*1.9;
c+=(K.S(d,70.,.09,.0012,T)*1.5+K.S(d,170.,.11,.0008,T)*.8+K.S(d,420.,.1+.6*band*(1.-rift),.00055,T)*.6)*Stars;   // (below the trees too: the ground breaks off there)
return c*Bright;
'''


def sky(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    out(custom(m, SKY, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': time(m), 'Bright': scalar(m, 'Bright', 1.), 'Stars': scalar(m, 'Stars', 1.)}), P.MP_EMISSIVE_COLOR)


def clear(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE)
    v = vc(m); out(v, P.MP_BASE_COLOR); out(const(m, .06), P.MP_ROUGHNESS); out(const(m, .5), P.MP_SPECULAR); out(v, P.MP_OPACITY, 'A')


def curtain(m):
    m.set_editor_property('two_sided', True); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); v = vc(m)
    c = custom(m, NOISE + 'float2 u=UV;float nub=F.N(u*float2(240.,60.))*.5+F.N(u*float2(70.,210.))*.5;float3 c=VC.rgb*lerp(.68,1.08,nub)*lerp(.85,1.05,F.N(float2(u.x*33.,u.y*2.)));Sub=c*VA;return c;', {'UV': uv(m), 'VC': v, 'VA': (v, 'A')}, extra=[('Sub', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_SUBSURFACE_COLOR, 'Sub'); out(const(m, .95), P.MP_ROUGHNESS); out(const(m, .1), P.MP_SPECULAR)


def glowmat(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    col = node(m, unreal.MaterialExpressionVectorParameter, parameter_name='Color', default_value=unreal.LinearColor(1, .5, .7, 1))
    out(custom(m, 'float f=saturate(dot(normalize(N),normalize(V)));return C.rgb*B*lerp(.45,1.,f);', {'C': (col, ''), 'B': scalar(m, 'Bright', 2.), 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'V': node(m, unreal.MaterialExpressionCameraVectorWS)}), P.MP_EMISSIVE_COLOR)


LAVA = r'''
// V 0 at the glass's foot, 1 at its neck: yellow-hot at the bulb, magenta above, violet in the middle; slow blobs rise and sink
float v=UV.y,x=(frac(UV.x*2.)-.5);float b=0;
[unroll]for(int i=0;i<6;++i){float s=i*1.7;float y=.5+.46*sin(T*(.11+.023*i)+s*2.1);float cx=.28*sin(s*3.+T*.07);float r=.1+.05*frac(s*.37);float2 q=float2((x-cx)*.42,v-y);b+=r*r/(dot(q,q)+.0009);}
b+=.05/(v*v*6.+.02);float m=smoothstep(.9,1.3,b);
float3 liquid=lerp(float3(1.1,.12,.16),float3(.5,.03,.6),smoothstep(.05,.55,v));liquid=lerp(liquid,float3(.75,.05,.3),smoothstep(.6,1.,v));
float3 wax=lerp(float3(1.5,.95,.3),float3(1.5,.22,.28),smoothstep(.0,.45,v));return lerp(liquid,wax,m)*Bright;
'''


def lava(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); out(custom(m, LAVA, {'UV': uv(m), 'T': time(m), 'Bright': scalar(m, 'Bright', .55)}), P.MP_EMISSIVE_COLOR)


# (2026-12-15) The Entities (the 2D game's Phase 12: "a readable seated humanoid silhouette formed from the same smooth, changing
# gray/tie-dye light language as the City Day 6 planar portal"): slow smooth swirls of grey turning through the colours over the
# body, brighter at its rim so the shape reads against the brown room; Phase sets each one apart.
ENTITY = NOISE + r'''
float t=T*.22+Phase*7.;
float2 q=float2(P.x*.7+P.y*.7,P.z)/34.;
float a=F.B(q+float2(sin(t*.7),cos(t*.6))*1.3+F.B(q*1.7-t*.3)*1.6);
float b=F.B(q*1.3-float2(t*.4,-t*.2)+a*2.2+5.);
float hue=frac(a*1.3+b*.7+t*.11+Phase);
float3 tie=saturate(abs(frac(hue+float3(0.,.333,.667))*6.-3.)-1.);
float g=lerp(.3,.85,b);
tie=lerp(float3(g,g,g),tie*lerp(.6,1.,b),.62);
float3 c=lerp(float3(g,g,g),tie,smoothstep(.45,.8,a));
float rim=pow(1.-saturate(abs(dot(normalize(N),normalize(V)))),2.);
return c*Bright*(1.+rim*1.4);
'''


def entity(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('used_with_skeletal_mesh', True); m.set_editor_property('two_sided', True)
    out(custom(m, ENTITY, {'P': wp(m), 'T': time(m), 'Phase': scalar(m, 'Phase', 0.), 'Bright': scalar(m, 'Bright', 1.05),
                           'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'V': node(m, unreal.MaterialExpressionCameraVectorWS)}), P.MP_EMISSIVE_COLOR)


# (2026-12-15, the activation's end) The portal over the table map: inside, the Entities' smooth grey and tie-dye light drawn into a
# slow spiral; round it a ring of sparks thrown off along its edge, as a sling-ring portal (the user: "a dr strange live action feel").
# The disc's UV is 0..1 across it; Open (0..1) grows it from a point.
PORTAL = NOISE + r'''
float2 c=UV-.5;float r=length(c)*2.;float a=atan2(c.y,c.x);float R=max(Open,.001);float rr=r/R;
float t=T*.5;float sw=a+3./(rr+.25)-t*1.6;float2 q=float2(cos(sw),sin(sw))*rr*3.+5.;
float m=F.B(q+t*.2);float m2=F.B(q*1.7-t*.3+m*2.);float hue=frac(m*1.2+m2*.6+t*.05);
float3 tie=saturate(abs(frac(hue+float3(0.,.333,.667))*6.-3.)-1.);float g=lerp(.35,.9,m2);
float3 inner=lerp(float3(g,g,g),tie,smoothstep(.4,.8,m))*smoothstep(1.,.55,rr)*(.7+.5*smoothstep(.3,0.,rr));
float ang=a/6.2832;float s1=F.N(float2(ang*90.-T*14.,rr*6.));float s2=F.N(float2(ang*150.+T*21.,rr*9.+3.));
float ring=exp(-abs(rr-1.)*18.)*1.4;float sparks=smoothstep(.62,.9,max(s1,s2))*exp(-max(rr-1.,0.)*7.)*smoothstep(.75,1.,rr);
float3 fire=float3(1.6,.55,.12)*(ring+sparks*2.2);
Mask=saturate(step(rr,1.)+step(.08,sparks+ring*.15))*step(.002,Open);
return (inner+fire)*Bright;
'''


def portal(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True)
    c = custom(m, PORTAL, {'UV': uv(m), 'T': time(m), 'Open': scalar(m, 'Open', 1.), 'Bright': scalar(m, 'Bright', 1.6)}, extra=[('Mask', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY_MASK, 'Mask')


# (2026-12-15) The mirror fold: the picture folded into turning kaleidoscope wedges toward its edges, the colours split, as the room
# comes apart (a post-process blendable; Fold and Pulse from MPC_CabinShow, 0 leaves the picture as it is).
MIRROR_UV = r'''
float2 c=UV-.5;float asp=View.ViewSizeAndInvSize.x*View.ViewSizeAndInvSize.w;c.x*=asp;float r=length(c);float a=atan2(c.y,c.x);
float seg=6.28318/6.;float a2=abs(fmod(a+T*.12+62.8318,seg)-seg*.5)+T*.05;float2 k=float2(cos(a2),sin(a2))*r*(1.-.08*Fold*sin(r*16.-T*2.5));
float m=smoothstep(.16,.62,r)*Fold;float2 o=lerp(c,k,m);o.x/=asp;float2 sh=(UV-.5)*(.006+.012*Pulse)*Fold;
R2=o+.5+sh;B2=o+.5-sh;return o+.5;
'''
MIRROR_MIX = r'''
float3 c=float3(R.r,G.g,B.b);float2 d=UV-.5;float r=length(d);
float hue=frac(r*1.4-T*.08);float3 tie=saturate(abs(frac(hue+float3(0.,.333,.667))*6.-3.)-1.);
return lerp(c,c*(.75+.5*tie),Fold*smoothstep(.2,.7,r)*.5)*(1.+.25*Pulse*Fold);
'''


def mirror(m):
    m.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
    m.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    t = time(m); fold = mpcp(m, 'Fold'); pulse = mpcp(m, 'Pulse'); tc = uv(m)
    u = custom(m, MIRROR_UV, {'UV': tc, 'T': t, 'Fold': fold, 'Pulse': pulse}, kind=F2, extra=[('R2', F2), ('B2', F2)])
    def scene(pin):
        s = node(m, unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0); link(u, s, 'UVs', pin); return s
    r, g, b = scene('R2'), scene(''), scene('B2')
    out(custom(m, MIRROR_MIX, {'R': (r, 'Color'), 'G': (g, 'Color'), 'B': (b, 'Color'), 'UV': uv(m), 'T': time(m), 'Fold': mpcp(m, 'Fold'), 'Pulse': mpcp(m, 'Pulse')}), P.MP_EMISSIVE_COLOR)


def ui_texture(name):
    """An image drawn straight to the screen (the Entities' lines): no mips, no streaming, kept sharp."""
    t = unreal.AssetImportTask(); t.filename = str(SRC / f'{name}.png'); t.destination_path = DEST; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False
    TOOLS.import_asset_tasks([t]); tex = unreal.load_asset(f'{DEST}/{name}'); tex.set_editor_property('srgb', True)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON); tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI); tex.set_editor_property('never_stream', True)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False); unreal.log(f'CHUCK_CABIN_TEXTURE {name}')


if not ONLY or 'T_CabinEntityLine' in ONLY:
    for i in range(4): ui_texture(f'T_CabinEntityLine{i}')

spray, leaves = texture('T_CabinFirSpray'), texture('T_CabinLeaves')
for name, fn in (('M_CabinSurface', surface), ('M_CabinBark', bark), ('M_CabinNeedle', leafmat(spray, (.85, .95, .8), .55, 2.6)), ('M_CabinLeaves', leafmat(leaves, (.9, .95, .8), .5, 2.2)), ('M_CabinDead', leafmat(leaves, (3., .85, .7), .3, 1.6)), ('M_CabinGround', ground), ('M_CabinSky', sky),
                 ('M_CabinClear', clear), ('M_CabinCurtain', curtain), ('M_CabinGlow', glowmat), ('M_CabinLava', lava), ('M_CabinEntity', entity),
                 ('M_CabinPortal', portal), ('M_CabinMirror', mirror)): material(name, fn)

# (2026-12-15, the user: "give the bushes in cabin the same fade on proximity effect that chult has so that the camera doesnt get lost
# walking through here") Chult's see-through fade (Tools/chult_foliage_fade.py) on the leaves, the brown ferns and the needles (the
# young trees at the edges; the crowns are above its reach). AChultFoliageFade runs in the cabin (ACabinSetting::Wake).
_fade_src = Path(__file__).with_name('chult_foliage_fade.py'); _fade = {'__file__': str(_fade_src), '__name__': 'chult_foliage_fade'}
exec(compile(_fade_src.read_text(encoding='utf-8'), str(_fade_src), 'exec'), _fade)
for name in ('M_CabinLeaves', 'M_CabinDead', 'M_CabinNeedle'):
    if not ONLY or name in ONLY: _fade['apply'](unreal.load_asset(f'{DEST}/{name}'))

if os.environ.get('CHUCK_CABIN_MESHES', '1') != '0':
    SLOTS = {'CabinBark': 'M_CabinBark', 'CabinNeedle': 'M_CabinNeedle', 'CabinLeaves': 'M_CabinLeaves', 'CabinSurface': 'M_CabinSurface'}
    MESH_ONLY = [n.strip() for n in os.environ.get('CHUCK_CABIN_MESH_ONLY', '').split(',') if n.strip()]
    for rec in json.loads((SRC / 'Derived/manifest.json').read_text(encoding='utf-8'))['assets']:
        file = SRC / 'Derived' / rec['file']
        if MESH_ONLY and file.stem not in MESH_ONLY: continue
        if hashlib.sha256(file.read_bytes()).hexdigest().upper() != rec['sha256']: raise RuntimeError(file.name + ' hash')
        t = unreal.AssetImportTask(); t.filename = str(file); t.destination_path = DEST; t.destination_name = file.stem; t.automated = True; t.replace_existing = True; t.save = False
        o = unreal.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH; o.automated_import_should_detect_type = False; o.import_materials = False; o.import_textures = False
        d = o.static_mesh_import_data; d.combine_meshes = True; d.auto_generate_collision = False; d.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE; d.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        t.options = o; TOOLS.import_asset_tasks([t]); mesh = unreal.load_asset(f'{DEST}/{file.stem}')
        if not mesh: raise RuntimeError('Import failed: ' + file.stem)
        for i, slot in enumerate(mesh.static_materials): mesh.set_material(i, unreal.load_asset(f'{DEST}/{SLOTS[str(slot.material_slot_name).split(".")[0]]}'))
        if file.stem in ('SM_CabinGiantCollision', 'SM_CabinOldFirCollision', 'SM_CabinLog', 'SM_CabinWindfall0', 'SM_CabinWindfall1', 'SM_CabinOldStump', 'SM_CabinStump', 'SM_CabinSaucer'): mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False); unreal.log(f'CHUCK_CABIN_MESH {file.stem} triangles={rec["triangles"]}')
unreal.log('CHUCK_CABIN_ASSETS done')
