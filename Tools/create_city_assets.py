"""The rainy city's materials (Claude, 2026-12-08; docs/regions/CITY.md): the arrival street the throw lands in, and the throw's
flight between worlds. (2026-12-10) M_CityStreet now lays CC0 Poly Haven photos (asphalt, concrete tiles, two bricks, castle
brick for the sewer, damaged plaster) and the neon, leaf and graffiti materials use ambientCG atlases: fetch them first with
Tools/Fetch-CityTextures.ps1 (SourceAssets/Props/City/Textures, kept out of Git); they import once to /Game/Art/City/Textures
(CHUCK_CITY_REIMPORT=1 to import again).

UnrealEditor-Cmd <uproject> "-ExecutePythonScript=<absolute path to this file>" -unattended -nosplash -NoLiveCoding

  M_CityStreet   opaque, lit: everything in the street built in CitySetting.cpp. Vertex alpha picks the surface
                 (kind = round((A*255-12)/25)); vertex RGB tints it. Everything is wet (it always rains):
                   0 asphalt (grain, patches, cracks, puddles that ring with drops)   5 windows (UV: columns, floors; lit at random)
                   1 concrete slabs (sidewalk joints, fallen leaves)                    6 glow (lamp glass, neon: emissive)
                   2 brick (courses, mortar, grime, streaks of wet)                     7 paint (doors, shutters, lines, signs)
                   3 dressed stone (pale blocks, Art Deco grandeur)                    8 cardboard and wood
                   4 metal (painted, worn to rust at the edges)                         9 render and plain concrete (stained)
                 Wet (scalar, 1) the rain's sheen; Glow (scalar, 1) every emissive kind.
  M_CitySky      unlit, two-sided: the overcast night dome; low cloud lit orange from below by the city, a darker top.
  M_CityRain     translucent, unlit: a falling streak on a quad (UV.y along it); vertex A its strength.
  M_CityVoid     unlit, two-sided: the sky between worlds the throw crosses; dusk blue over grey, slow Astral currents, stars.
  M_CityFar      unlit, opaque: the distant metropolis (2026-12-09, CitySetting.cpp BuildMetropolis). Vertex alpha picks the
                 surface as M_CityStreet's does, RGB tints it:
                   0 building body (dark at night, grey by day)          4 water (river and bay: dark, the city's light in it)
                   1 windows (UV columns, floors; lit at random, averaged  5 ground (wet; the avenues' street lights drawn in
                     where a window is smaller than a pixel: no shimmer)     from the world position on an 80 m grid)
                   2 glow (signs, clock faces, lamp lines)               6 traffic (UV.x along in metres: head and tail lights moving)
                   3 an aircraft warning light, blinking                 Day (0 night .. 1 overcast day), Lit (window share),
                 Origin (the city's origin, world), CloudZ (world Z where the low cloud begins). Haze thickens with distance
                 toward the cloud's under-colour; the tallest tops go into the cloud.
  M_CityCar      opaque, lit (glossy; clear coat is not reachable from Python): the traffic's vehicles (2026-12-09, CityTraffic.cpp). Vertex alpha picks the
                 surface as M_CityStreet's does, RGB tints it: 0 paint (glossy, rain beaded on it), 1 glass (dark,
                 glossy), 2 glow (head, tail and sign lights, a bus's lit inside: emissive), 3 rubber (tyres), 4 chrome,
                 5 plastic trim. Glow (scalar, 1) every emissive kind.
  M_CitySludge   opaque, lit, two-sided: the sewer's toxic sludge (2026-12-10): green veins drifting, crust, bubbles; emissive.
  M_CityNeon     unlit: neon tubes (CityDressing.cpp), the vertex colour times Bright, a few letters failing.
  M_CityLeaf     two-sided foliage, masked: maple-leaf cluster cards (LeafSet028), seeded by vertex R/G.
  M_CityGraffiti masked, lit: tags (GraffitiSet001 cells by UV), worn by place, scrubbed by vertex R.
With CHUCK_CITY_ONLY=M_CityStreet[,...] only those are rebuilt. A loaded material's graph is cleared and rebuilt.
"""
import os
import unreal

DEST = '/Game/Art/City'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ASSETS = unreal.EditorAssetLibrary
LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)
ONLY = [n.strip() for n in os.environ.get('CHUCK_CITY_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def node(mat, cls, **props):
    n = LIB.create_material_expression(mat, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin_b, pin_a=''):
    if not LIB.connect_material_expressions(a, pin_a, b, pin_b): raise RuntimeError(f'Material link failed: {pin_a} -> {pin_b}')


def out(expr, prop, pin=''):
    if not LIB.connect_material_property(expr, pin, prop): raise RuntimeError(f'Material output failed: {prop}')


def const(mat, v): return node(mat, unreal.MaterialExpressionConstant, r=v)


def scalar(m, name, v): return node(m, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)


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
    unreal.log(f'CHUCK_CITY_MATERIAL {name}')
    return mat


NOISE = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
};
Fn F;
'''

# (2026-12-10, the user: "a bit too bright", "more run down, more worn bricks") The photographed CC0 surfaces
# (Tools/Fetch-CityTextures.ps1, Poly Haven): imported once to /Game/Art/City/Textures; colour and normal only (roughness
# from the colour), so the material stays inside its sixteen samplers.
TEXDIR = '/Game/Art/City/Textures'
SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'SourceAssets', 'Props', 'City', 'Textures')
PHOTOS = ['asphalt_03', 'concrete_tiles_02', 'red_brick_03', 'brick_wall_10', 'castle_brick_02_red', 'damaged_plaster']


def photo(asset, role):
    name = f'T_{asset}_{role}'
    tex = unreal.load_asset(f'{TEXDIR}/{name}')
    if tex and not os.environ.get('CHUCK_CITY_REIMPORT'): return tex
    ASSETS.make_directory(TEXDIR)
    task = unreal.AssetImportTask(); task.filename = os.path.join(SRC, f'{asset}_{role}_2k.jpg'); task.destination_path = TEXDIR; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = unreal.load_asset(f'{TEXDIR}/{name}')
    tex.set_editor_property('srgb', role == 'diff')
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP if role == 'nor_dx' else unreal.TextureCompressionSettings.TC_DEFAULT)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False)
    return tex


def atlas(file, name, role):
    """An ambientCG atlas (graffiti tags, maple leaves): colour (sRGB), opacity (linear mask), normal."""
    tex = unreal.load_asset(f'{TEXDIR}/{name}')
    if tex and not os.environ.get('CHUCK_CITY_REIMPORT'): return tex
    ASSETS.make_directory(TEXDIR)
    task = unreal.AssetImportTask(); task.filename = os.path.join(SRC, file); task.destination_path = TEXDIR; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.save = False
    TOOLS.import_asset_tasks([task]); tex = unreal.load_asset(f'{TEXDIR}/{name}')
    tex.set_editor_property('srgb', role == 'color')
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP if role == 'normal' else
                            unreal.TextureCompressionSettings.TC_DEFAULT if role == 'color' else unreal.TextureCompressionSettings.TC_MASKS)
    ASSETS.save_loaded_asset(tex, only_if_is_dirty=False)
    return tex


def tobj(m, tex, normal=False, mask=False):
    st = unreal.MaterialSamplerType
    return node(m, unreal.MaterialExpressionTextureObject, texture=tex,
                sampler_type=st.SAMPLERTYPE_NORMAL if normal else st.SAMPLERTYPE_MASKS if mask else st.SAMPLERTYPE_COLOR)


# P world position (cm), N the world normal: the street is built unturned in its own frame, so world axes are its axes.
# Below SewerZ (world) is the sewer: older, darker, greener brick, slime low on the walls, no rain on it.
STREET = NOISE + r"""
float3 n=normalize(N);
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;float3 tq=round(VC.rgb*255.)/255.;   // (2026-12-18) hash seeds rounded to the vertex colour's bytes (see FAR)

float3 base=tint;float rough=.6;float metal=0.;float3 glow=0;float3 bend=0;float wet=Wet;
float up=saturate(n.z);
float sewer=step(P.z,SewerZ);wet*=1.-sewer*.6;
float3 t1=normalize(abs(n.z)>.9?float3(1,0,0):cross(float3(0,0,1),n)),t2=normalize(cross(n,t1));float2 fp=float2(dot(P,t1),dot(P,t2));
float2 tn=0;float tk=0;   // a photo's normal (DX: x right, y down the image) and how strongly it bends this surface
float3 tl=0;              // a photo's colour
float lt=dot(tint,float3(.3,.5,.2));float3 hue=tint/max(max(tint.r,max(tint.g,tint.b)),.001);
if(kind<.5){ // asphalt: the photo, patched and cracked; wide puddles in the low spots, ringing with drops
 float2 uv=P.xy/220.;tl=Texture2DSample(AD,ADSampler,uv).rgb;tn=Texture2DSample(AN,ANSampler,uv).rg*2-1;tk=.6;
 float patch=smoothstep(.55,.6,F.B(P.xy/900.));
 base=tl*.55*lerp(1.,.72,patch)*lerp(.85,1.1,F.N(P.xy/300.))*tint*1.7;
 float crack=(1.-smoothstep(.0,.004,abs(F.B(P.xy/260.)-.5)))*smoothstep(.62,.72,F.N(P.xy/170.+5.));base*=1.-crack*.45;
 float pud=smoothstep(.5,.58,F.B(P.xy/420.+3.1)*.8+F.N(P.xy/90.)*.2)*Puddles*(1.-sewer);
 rough=lerp(lerp(.55,.32,F.N(P.xy/60.)),.015,pud);base*=lerp(1.,.45,pud);tk*=1.-pud;
 float2 q=P.xy/32.;float2 id=floor(q);float2 c=id+float2(F.H(id),F.H(id+7.))*.8+.1;float ph=frac(T*1.4+F.H(id+3.));
 float r=length(q-c);float ring=exp(-pow((r-ph*.9)*14.,2.))*(1.-ph)*pud*RainK;
 bend=float3(normalize(q-c+.0001)*ring*.5,0);}
else if(kind<1.5){ // concrete slabs: the photo's tiles, stained, the joints dark and wet; fallen leaves; shallow puddles
 float2 uv=P.xy/260.;tl=Texture2DSample(CD,CDSampler,uv).rgb;tn=Texture2DSample(CN,CNSampler,uv).rg*2-1;tk=.8;
 base=tl*lerp(.75,1.,F.B(P.xy/70.))*tint*.95*lerp(1.,.7,smoothstep(.55,.8,F.B(P.xy/350.+9.)));
 rough=lerp(.5,.75,F.N(P.xy/90.));
 float pud=smoothstep(.62,.68,F.B(P.xy/300.+1.7))*Puddles*up*(1.-sewer);rough=lerp(rough,.02,pud);base*=lerp(1.,.55,pud);tk*=1.-pud;
 if(up>.5){
  float2 l=P.xy/22.;float2 li=floor(l);float lh=F.H(li+11.);float2 lf=frac(l)-.5-float2(F.H(li+2.)-.5,F.H(li+4.)-.5)*.5;
  float a=atan2(lf.y,lf.x)+lh*6.;float rr=length(lf);float shape=.15+.035*cos(a*5.)+.02*cos(a*2.);
  float leaf=(lh>.955)*(1.-smoothstep(shape-.02,shape,rr))*(1.-pud);
  float3 lc=lh>.99?float3(.26,.05,.02):lh>.975?float3(.3,.12,.03):float3(.24,.16,.05);
  base=lerp(base,lc,leaf);rough=lerp(rough,.3,leaf);tk*=1.-leaf;}}
else if(kind<2.5){ // brick: one of two photos by the building (sooty dark or red), old castle brick in the sewer; worn
 float pick=F.H(floor(tq.gb*97.));
 float S=lerp(lerp(190.,250.,step(.5,pick)),240.,sewer);float2 uv=float2(fp.x,-fp.y)/S;
 float3 ra=Texture2DSample(RD,RDSampler,uv).rgb,rb=Texture2DSample(WD,WDSampler,uv).rgb,rc=Texture2DSample(KD,KDSampler,uv).rgb;
 float2 na=Texture2DSample(RN,RNSampler,uv).rg,nb=Texture2DSample(WN,WNSampler,uv).rg,nc=Texture2DSample(KN,KNSampler,uv).rg;
 tl=lerp(lerp(ra,rb*1.25,step(.5,pick)),rc,sewer);tn=lerp(lerp(na,nb,step(.5,pick)),nc,sewer)*2-1;tk=1.;
 base=tl*lerp(float3(1,1,1),hue,.35)*lerp(.55,.85,lt);
 // wear: soot and rain streaks running down, a grimy foot, pale salt bloom in patches, a few bricks spalled dark
 float streak=F.N(float2(fp.x/16.,fp.y/380.))*.6+F.N(float2(fp.x/5.,fp.y/120.))*.4;
 base*=lerp(1.,.55,smoothstep(.48,.82,streak));
 base*=lerp(.45,1.,saturate((P.z-SewerZ*sewer-Ground*(1.-sewer))/260.));
 float salt=smoothstep(.62,.75,F.B(fp/140.+4.))*(1.-sewer);base=lerp(base,float3(.36,.34,.3)*lt,salt*.35);
 rough=lerp(.9,.5,smoothstep(.45,.8,streak));
 // the sewer: green-black slime low on the walls, wet glistening, moss in the joints
 float slime=sewer*saturate(1.-(P.z-SewerFloor)/(180.+F.N(fp/60.)*120.));
 base=lerp(base*float3(.75,.85,.7),float3(.035,.05,.025),slime*.85);rough=lerp(rough,.18,slime+sewer*.25);}
else if(kind<3.5){ // dressed stone: pale blocks 120 x 60, fine joints, weathered darker low and in streaks
 float2 q=fp/float2(120.,60.);q.x+=.5*fmod(floor(q.y),2.);float2 id=floor(q),f=frac(q);
 float jn=min(min(f.x,1-f.x)*120.,min(f.y,1-f.y)*60.);float j=smoothstep(.3,1.,jn);
 float h=F.H(id+tq.r*9.);
 float2 uv=float2(fp.x,-fp.y)/300.;tn=Texture2DSample(PN,PNSampler,uv).rg*2-1;tk=.35;
 base=float3(.36,.34,.32)*tint*lerp(.85,1.05,h)*lerp(.55,1.,j)*lerp(.8,1.,F.B(fp/50.));
 float streak=F.N(float2(fp.x/30.,fp.y/600.));base*=lerp(1.,.65,smoothstep(.45,.85,streak));
 rough=lerp(.75,.35,smoothstep(.4,.8,streak));}
else if(kind<4.5){ // metal: painted, worn through to rust
 float w=F.B(P.xy/14.+P.z/11.);float rust=smoothstep(.55,.72,w);
 base=lerp(tint*.8,float3(.24,.1,.04),rust);metal=lerp(.55,.15,rust);rough=lerp(.35,.85,rust);}
else if(kind<5.5){ // windows: UV.x columns, UV.y floors; frames, mullions, glass; rooms behind some, curtains, blinds
 float2 id=floor(UV),f=frac(UV);
 // (2026-12-12, "some building window lights glitchy" again, by day) edges anti-aliased over a pixel, not hard steps
 float2 aw=max(fwidth(UV),1e-4);
 float fr=saturate((f.x-.12)/aw.x+.5)*saturate((.88-f.x)/aw.x+.5)*saturate((f.y-.16)/aw.y+.5)*saturate((.86-f.y)/aw.y+.5);
 float mull=saturate((abs(f.x-.5)-.018)/aw.x+.5);   // a sash bar down the middle
 float h=F.H(id+tq.b*31.);float lit=step(1.-Lit,h);
 float3 room=lerp(float3(1.,.5,.2),float3(1.,.7,.42),F.H(id+2.))*lerp(.45,1.,F.H(id+8.));   // (some dim: a lamp in a far room)
 room=lerp(room,float3(.55,.7,1.),step(.9,F.H(id+21.)));     // a television's blue in a few
 float2 g=(f-float2(.12,.16))/float2(.76,.7);                  // the glass's own 0..1
 float wall=lerp(.55,.95,smoothstep(.0,.9,g.y))*lerp(.8,1.,1.-abs(g.x-.5));   // the room's back wall: brighter up toward its lamp
 float cur=F.H(id+5.);
 float side=cur<.45?smoothstep(.2,.17,g.x)+smoothstep(.8,.83,g.x):0.;            // curtains drawn to the sides
 float blind=(cur>.75)?step(1.-lerp(.3,.9,F.H(id+6.)),1.-g.y)*(.55+.3*step(.5,frac(g.y*22.))):0.;   // a blind part way down
 room*=wall*(1.-side*.75)*(1.-blind*.6);
 float frameZ=1.-fr*mull;
 // (2026-12-10, the user: "some window lights glitch") where a window is only a few pixels the hard edges above shimmered
 // and crawled: blend to each window's average as it shrinks
 float2 fw=fwidth(UV);float far=saturate(max(fw.x,fw.y)*8.-.3);   // (2026-12-12: from ~25 px a window, whole by ~6)
 base=lerp(float3(.02,.025,.03),tint*.35,lerp(frameZ,.45,far));rough=lerp(.34,.6,lerp(frameZ,.4,far));   // (2026-12-14, the user's window glitch video: dark glass at .05 sparkled with reflection noise by the fire escapes)
 glow=lerp(room*lit*fr*mull,float3(1.,.6,.3)*lit*.3,far)*.55*Glow;}
else if(kind<6.5){ // glow: lamp glass and neon
 base=tint*.2;rough=.2;glow=tint*3.*Glow;}
else if(kind<7.5){ // paint: doors, shutters, lines, signs: chipped, grimy low
 float chip=smoothstep(.66,.72,F.B(P.xy/9.+P.z/7.));
 base=lerp(tint*lerp(.75,1.,F.N(P.xy/30.+P.z/25.)),float3(.18,.16,.14),chip*.6)*lerp(.6,1.,saturate((P.z-Ground)/200.));rough=lerp(.45,.8,chip);}
else if(kind<8.5){ // cardboard and wood: streaked
 float s=F.N(float2(fp.x/2.,fp.y/40.))*.6+F.N(float2(fp.x/.6,fp.y/10.))*.4;base=tint*lerp(.6,1.,s)*.85;rough=.8;wet*=.5;}
else{ // render and plain concrete: the damaged plaster photo, its brick showing where it has fallen away; stained
 float2 uv=float2(fp.x,-fp.y)/260.;tl=Texture2DSample(PD,PDSampler,uv).rgb;tn=Texture2DSample(PN,PNSampler,uv).rg*2-1;tk=.9;
 float st=F.N(float2(fp.x/25.,fp.y/300.));
 base=tl*hue*lerp(.5,.8,lt)*lerp(1.,.6,smoothstep(.5,.85,st))*lerp(.6,1.,saturate((P.z-Ground)/220.));
 base=lerp(base,base*float3(.7,.8,.65),sewer);rough=lerp(.85,.55,smoothstep(.5,.85,st));}
// the rain: darker, glossier, more so on what faces up
float w=wet*lerp(.55,1.,up);
base*=lerp(1.,.6,w)*Dim*lerp(1.,.6,sewer);rough=lerp(rough,rough*.4,w);
float3 nw=n+(t1*tn.x-t2*tn.y)*tk*.6;
Base=base;Rough=saturate(rough);Metal=metal;Glow3=glow;
return normalize(nw+bend);
"""


def street(m):
    m.set_editor_property('tangent_space_normal', False)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    tx = {}
    for key, asset in (('A', 'asphalt_03'), ('C', 'concrete_tiles_02'), ('R', 'red_brick_03'), ('W', 'brick_wall_10'), ('K', 'castle_brick_02_red'), ('P', 'damaged_plaster')):
        tx[key + 'D'] = tobj(m, photo(asset, 'diff'))
        tx[key + 'N'] = tobj(m, photo(asset, 'nor_dx'), normal=True)
    ins = {'P': node(m, unreal.MaterialExpressionWorldPosition), 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'VC': vc, 'VA': (vc, 'A'),
           'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'T': node(m, unreal.MaterialExpressionTime),
           'Wet': scalar(m, 'Wet', 1.), 'Glow': scalar(m, 'Glow', 1.), 'Lit': scalar(m, 'Lit', .26), 'Puddles': scalar(m, 'Puddles', 1.),
           'RainK': scalar(m, 'RainK', 1.), 'Dim': scalar(m, 'Dim', .8),
           'SewerZ': scalar(m, 'SewerZ', -1e9), 'SewerFloor': scalar(m, 'SewerFloor', -1e9), 'Ground': scalar(m, 'Ground', 0.)}
    ins.update(tx)
    c = custom(m, STREET, ins, extra=[('Base', F3), ('Rough', F1), ('Metal', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR, 'Base'); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_METALLIC, 'Metal'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3'); out(c, P.MP_NORMAL)
    out(const(m, .5), P.MP_SPECULAR)


SKY = NOISE + r'''
float3 d=-normalize(D);float el=d.z;   // (the dome faces in)
float c1=F.B(d.xy/(.35+abs(el))*1.6+float2(T*.004,T*.002));float c2=F.B(d.xy/(.3+abs(el))*4.+float2(-T*.006,T*.003));
float cloud=saturate(c1*.7+c2*.4);
float glowLow=exp(-max(el,0.)*5.);          // the city's light on the cloud's underside, strongest low
float3 top=lerp(float3(.012,.016,.028),float3(.04,.045,.06),cloud);
float3 low=lerp(float3(.11,.07,.05),float3(.2,.12,.07),cloud);
float3 c=lerp(top,low,glowLow);
c=lerp(c,float3(.05,.06,.08),saturate(-el*3.));  // under the horizon: the far city's haze
// (2026-12-10) the day city: an even pale grey overcast (References/City/day-*.png), darker grey drifts of cloud, brightest
// low toward the horizon, a faint warm-lavender cast
float3 dtop=lerp(float3(.62,.64,.7),float3(.44,.46,.52),cloud);
float3 dlow=lerp(float3(.8,.79,.8),float3(.66,.66,.69),cloud*.7);
float3 dc=lerp(dtop,dlow,exp(-max(el,0.)*3.5));
dc=lerp(dc,float3(.5,.52,.56),saturate(-el*3.));
c=lerp(c,dc,Day);
return c*Bright;
'''


def sky(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    c = custom(m, SKY, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 1.), 'Day': scalar(m, 'Day', 0.)})
    out(c, P.MP_EMISSIVE_COLOR)


RAIN = r'''
float across=1.-abs(UV.x-.5)*2.;float along=sin(saturate(UV.y)*3.14159);
Op=saturate(pow(across,3.)*along*.42)+VA*0.;   // (the engine Plane carries no vertex colour; 2026-12-10: fainter, "a bit too heavy")
return float3(.7,.75,.85)*.9*Bright;
'''


def rain(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True)
    m.set_editor_property('used_with_instanced_static_meshes', True)   # (the streaks are instances; without it a package draws nothing)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, RAIN, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'VA': (vc, 'A'), 'Bright': scalar(m, 'Bright', 1.)}, extra=[('Op', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


VOID = NOISE + r'''
float3 d=-normalize(D);float el=d.z;   // (the dome faces in)
float3 top=float3(.05,.1,.2),mid=float3(.24,.32,.42),low=float3(.32,.3,.33);
float3 c=el>0.?lerp(mid,top,pow(el,.6)):lerp(mid,low,pow(-el,.5));
// Astral currents: slow oily bands of teal and violet across the sky
float2 q=float2(atan2(d.y,d.x)*2.,el*3.);
float band=F.B(q*1.4+float2(T*.01,0))*.6+F.B(q*3.7-float2(0,T*.02))*.4;
float oil=smoothstep(.55,.75,band);
c+=oil*lerp(float3(.05,.25,.3),float3(.2,.08,.3),F.N(q*2.))*.6;
// stars, faint, high up
float2 s=float2(atan2(d.y,d.x),el)*220.;float2 si=floor(s);float sh=F.H(si);
c+=(sh>.996)*smoothstep(.35,0.,length(frac(s)-.5))*saturate(el*3.)*float3(.8,.85,1.);
return c*Bright;
'''


def void(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    c = custom(m, VOID, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 1.)})
    out(c, P.MP_EMISSIVE_COLOR)


FAR = NOISE + r"""
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;float3 tq=round(VC.rgb*255.)/255.;   // (2026-12-18) hash seeds from the vertex colour rounded to its bytes: interpolated it wobbles in the last bits across a face, and the hash turned a far window lit and dark pixel by pixel (speckled windows from the overpass)
float d=length(P-Cam);float3 L=P-Origin.xyz;
float night=1.-Day;
float3 c=tint*lerp(.028,.42,Day);float3 glow=0;
if(kind<.5){}
else if(kind<1.5){ // windows
 float2 id=floor(UV),f=frac(UV);float2 w=fwidth(UV);float far=saturate(max(w.x,w.y)*4.-.3);
 float chunk=F.H(floor(id/float2(5.,3.))+tq.b*51.+tq.r*7.);
 float share=Lit*lerp(.25,1.6,chunk)*lerp(.6,1.3,F.H(float2(tq.r*91.,tq.g*37.)));
 float lit=step(1.-share,F.H(id+tq.b*97.+tq.g*13.));
 float2 aw=max(w,1e-4);   // (2026-12-12) anti-aliased edges
 float fr=saturate((f.x-.14)/aw.x+.5)*saturate((.86-f.x)/aw.x+.5)*saturate((f.y-.2)/aw.y+.5)*saturate((.84-f.y)/aw.y+.5);
 float3 room=lerp(float3(1.,.64,.32),float3(.8,.88,1.),step(.82,F.H(id+3.)));
 float g=lerp(lit*fr,saturate(share)*.47,far);
 glow=room*g*1.15*(night+.4*Day);   // (2026-12-10: by day the lit offices still show warm, References/City/day-avenue.png)
 // (2026-12-10) by day the walls are stone and glass greys, the seed (a random colour) only shading them: it had painted
 // whole towers purple and pink in the day city
 float3 stone=lerp(float3(.3,.31,.33),float3(.46,.44,.41),tint.r)*lerp(.85,1.1,tint.g);
 float3 glass=lerp(float3(.2,.23,.27),float3(.3,.33,.37),tint.b);
 c=lerp(tint*.03,lerp(stone,glass,lerp(1.,fr,1.-far)*.7)*(1.-far*.25),Day);}
else if(kind<2.5){glow=tint*2.6*lerp(1.,.35,Day);c=tint*lerp(.1,.6,Day);}
else if(kind<3.5){float ph=frac(T*.5+F.H(floor(L.xy/2000.)));float b=smoothstep(0.,.06,ph)*(1.-smoothstep(.3,.42,ph));glow=float3(1.,.012,.006)*3.2*b*lerp(1.,.75,Day);c=float3(.05,.004,.004);}   // (2026-12-19) aviation obstruction beacons: deep red, a soft 0.6 s flash at 30 a minute, one tower in step
else if(kind<4.5){ // water: dark, the city's light broken in it
 float rip=F.N(float2(L.x*.004,L.y*.0004+T*.08))*F.N(float2(L.x*.0011+T*.03,L.y*.0021));
 c=lerp(float3(.006,.008,.011),float3(.2,.23,.26),Day);
 glow=float3(1.,.62,.3)*smoothstep(.35,.7,rip)*.18*night;}
else if(kind<5.5){ // ground: wet asphalt; the avenues every 80 m and their lamps every 30 m
 c=lerp(float3(.006,.006,.007),float3(.16,.17,.18),Day);
 float2 g=L.xy/8000.;float2 fw=fwidth(g);
 float2 a=abs(frac(g+.5)-.5)*8000.;   // cm from the nearest avenue's middle
 float road=max(step(a.x,600.),step(a.y,600.));
 c*=lerp(1.,.6,road);
 float2 la=abs(a-560.);   // the lamp rows down each side
 float2 lamp2=step(la,60.+fw*8000.*.5);
 float along=max(lamp2.x*smoothstep(.12,.0,abs(frac(L.y/3000.)-.5)-.38),lamp2.y*smoothstep(.12,.0,abs(frac(L.x/3000.)-.5)-.38));
 float farA=saturate(max(fw.x,fw.y)*8000./900.);
 float lampLine=lerp(along,max(lamp2.x,lamp2.y)*.35,farA);
 glow=float3(1.,.6,.28)*lampLine*2.2*night+float3(1.,.6,.3)*road*.012*night;}
else if(kind<6.5){ // traffic: dashes moving along UV.x (metres) at UV.y's speed sign
 float m=UV.x/28.+T*sign(UV.y-.5)*.6;float car=step(.84,frac(m))*step(.35,F.H(float2(floor(m),UV.y*7.)));
 float far2=saturate(fwidth(UV.x)/6.);float dash=lerp(car,.1,far2);
 glow=lerp(float3(1.,.08,.04),float3(1.,.92,.8),step(.5,UV.y))*dash*2.*lerp(1.,.5,Day);c=float3(.01,.01,.01);}
float hz=1.-exp(-d/HazeLen);
float3 haze=lerp(float3(.075,.055,.048),float3(.36,.39,.43),Day);
float cl=smoothstep(CloudZ,CloudZ+16000.,P.z)*.9;
float3 col=lerp(c,haze,saturate(hz*.93+cl));
col+=glow*(1.-hz*.82)*(1.-cl*.8);
return col;
"""


def far(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, FAR, {'VC': vc, 'VA': (vc, 'A'), 'UV': node(m, unreal.MaterialExpressionTextureCoordinate),
                        'P': node(m, unreal.MaterialExpressionWorldPosition), 'Cam': node(m, unreal.MaterialExpressionCameraPositionWS),
                        'T': node(m, unreal.MaterialExpressionTime), 'Day': scalar(m, 'Day', 0.), 'Lit': scalar(m, 'Lit', .42),
                        'HazeLen': scalar(m, 'HazeLen', 260000.),
                        'Origin': node(m, unreal.MaterialExpressionVectorParameter, parameter_name='Origin', default_value=unreal.LinearColor(0, 0, 0, 0)),
                        'CloudZ': scalar(m, 'CloudZ', 34000.)})
    out(c, P.MP_EMISSIVE_COLOR)



# (2027-01-01, the user: "make cars look better in all places they appear") Paint with a fine metal flake under a wet gloss, road dust
# and splash up from the sills; glass through which the far windows and the seats show; tyres with a tread, rims; the wheels (kinds 6
# and 7, their UVs the place on the wheel from its axle) turned at Spin (rad/s). Where a vertex is on the vehicle comes in its UVs
# (u 20 + metres along it, v metres up, or how far up a pane); plain pieces, and the trike, have small ones and take no dust.
CAR = NOISE + r'''
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;float3 base=tint;float rough=.4;float metal=0.;float3 glow=0;
float beads=step(.82,F.N(L.xy/1.1+L.z*.7))*saturate(N.z+.4);   // rain beaded on the upper surfaces
float car=step(5.,UV.x);float near=1.-smoothstep(300.,1400.,Dist);
if(kind<.5)
{
    float flake=F.H(floor(L.xy/.14)+floor(L.z/.14)*17.3);
    base=tint*(1.+near*(flake-.5)*.5);metal=.25*car;base=lerp(base,base*1.5+.004,metal);rough=lerp(.16,.3,beads);
    float dust=car*saturate(smoothstep(.62,.24,UV.y+.1*F.B(L.xz/22.))*.75+.1*F.B(L.xy/60.));
    base=lerp(base,float3(.1,.088,.072),dust*.55);rough=lerp(rough,.62,dust);metal*=1.-dust;
}
else if(kind<1.5)
{
    rough=lerp(.03,.22,beads*.6);base=tint*.16;
    if(car>.5&&tint.g>.45)   // crazed in a crash
    {
        float2 q=float2(L.x+L.y,L.z)/3.2;float2 i=floor(q);float d1=9,d2=9;
        for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++){float2 g=i+float2(a,b);float2 o=g+float2(F.H(g),F.H(g+5.1))-q;float d=dot(o,o);if(d<d1){d2=d1;d1=d;}else d2=min(d2,d);}
        float cr=1.-smoothstep(.02,.12,sqrt(d2)-sqrt(d1));base=lerp(tint*.35,float3(.75,.78,.8),cr);rough=lerp(.25,.7,cr);
    }
    else if(car>.5&&abs(NL.y)>.5)   // through a side pane: the far panes' daylight, the seats against it
    {
        float3 v=normalize(VL);float t=110./max(.15,abs(v.y)),H=abs(L.y)>110.?168.:48.;float up=UV.y+v.z*t/H,x=L.x+v.x*t;
        float far1=smoothstep(.06,.12,up)*smoothstep(.92,.84,up);
        float xs=L.x+v.x*t*.35,zs=UV.y*H+v.z*t*.35;float2 h=float2(fmod(abs(xs+400.),84.)-42.,zs);
        float seat=max(step(length(float2(h.x/8.,(h.y-27.)/8.)),1.),step(abs(h.x+2.),9.)*step(h.y,19.));
        base=lerp(float3(.006,.007,.008),float3(.085,.1,.11),far1*(1.-seat));
    }
}
else if(kind<2.5){base=tint*.15;rough=.15;glow=tint*4.*Glow;if(car>.5&&tint.b>.1&&tint.g<.3){float2 h=float2(fmod(abs(L.x+600.),80.)-40.,UV.y);float seat=step(abs(h.x),14.)*step(h.y,.34)+step(abs(h.x-2.),7.)*step(h.y,.46);glow*=1.-.75*saturate(seat);glow*=lerp(.55,1.25,smoothstep(.1,.95,UV.y));}}
else if(kind<3.5){rough=.82;}
else if(kind<4.5){metal=1.;rough=.22;}
else if(kind<5.5){rough=lerp(.62,.45,beads);}
else if(kind<6.5)
{
    rough=.86;float r=length(UV);float a=atan2(UV.y,UV.x);
    base=tint*lerp(1.,1.5,near*step(.5,frac(r*90.)));if(abs(NL.y)<.4)base*=lerp(1.,step(.22,frac(a*14.+L.y*.16*sign(frac(L.y*.11)-.5))),near*.7);
    base=lerp(base,float3(.07,.062,.052),.35*F.N(UV*9.));
}
else{metal=1.;rough=.27;base=lerp(tint,float3(.07,.06,.05),.3*F.N(UV*14.+3.));}
Rough=rough;Metal=metal;Glow3=glow;
return base;
'''


def car(m):
    vc = node(m, unreal.MaterialExpressionVertexColor)
    uv = node(m, unreal.MaterialExpressionTextureCoordinate)
    def local(src, src_basis=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, dst=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL):
        t = node(m, unreal.MaterialExpressionTransform, transform_source_type=src_basis, transform_type=dst); link(src, t, ''); return t
    at = node(m, unreal.MaterialExpressionTransformPosition, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
              transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    link(node(m, unreal.MaterialExpressionWorldPosition), at, '')
    n = node(m, unreal.MaterialExpressionVertexNormalWS)
    into = custom(m, 'return -V;', {'V': node(m, unreal.MaterialExpressionCameraVectorWS)})
    c = custom(m, CAR, {'VC': vc, 'VA': (vc, 'A'), 'L': at, 'N': n, 'NL': local(n), 'VL': local(into), 'UV': uv, 'Dist': node(m, unreal.MaterialExpressionPixelDepth), 'Glow': scalar(m, 'Glow', 1.)},
               extra=[('Rough', F1), ('Metal', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_METALLIC, 'Metal'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3')
    out(const(m, .5), P.MP_SPECULAR)
    turn = custom(m, 'if(VA*255.<150.||Spin==0.)return 0;float a=fmod(T*Spin,6.2831853);float2 d=UV*100.;float c=cos(a),s=sin(a);return float3(d.x*c+d.y*s-d.x,0,d.y*c-d.x*s-d.y);',
                  {'VA': (vc, 'A'), 'UV': uv, 'T': node(m, unreal.MaterialExpressionTime), 'Spin': scalar(m, 'Spin', 0.)})
    out(local(turn, unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD), P.MP_WORLD_POSITION_OFFSET)


# (2026-12-10, CITY.md "Toxic sludge": glowing green, clearly unlike water) The sewer's sludge films, pools and pours
# (CitySewer.cpp BuildToxicWorks): a glossy dark-green body with bright veins drifting through it and a dull crust in
# patches; on the pours (steep faces) the veins run downward. Lit, so the lamps glint on it; its glow is its own.
SLUDGE = NOISE + r'''
float3 n=normalize(N);float up=saturate(n.z);
float t=T*Speed;
float2 q=up>.5?P.xy/55.:float2((P.x+P.y)/40.,P.z/30.+t*2.2);
float a=F.B(q+float2(t*.35,t*.22));float b=F.B(q*2.3-float2(t*.28,-t*.41)+3.);
float vein=smoothstep(.42,.78,a*.6+b*.5);
float crust=smoothstep(.6,.8,F.B(P.xy/80.+7.))*up;
float2 bc=P.xy/9.;float bub=step(.985,F.H(floor(bc)+floor(t*3.)))*smoothstep(.38,.18,length(frac(bc)-.5))*up;   // a few round bubbles, flickering
Rough=lerp(.06,.55,crust);
Glow3=lerp(float3(.12,.45,.02),float3(.5,.85,.1),vein)*lerp(.35,1.5,vein)*(1.-crust*.85)*Glow+bub*float3(.45,.8,.15)*Glow;
return lerp(float3(.06,.2,.02),float3(.05,.06,.03),crust);
'''


def sludge(m):
    c = custom(m, SLUDGE, {'P': node(m, unreal.MaterialExpressionWorldPosition), 'N': node(m, unreal.MaterialExpressionVertexNormalWS),
                           'T': node(m, unreal.MaterialExpressionTime), 'Speed': scalar(m, 'Speed', .35), 'Glow': scalar(m, 'Glow', 1.)},
               extra=[('Rough', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3')
    out(const(m, .5), P.MP_SPECULAR)
    m.set_editor_property('two_sided', True)


# (2026-12-10, the user: "the shop district and jazz street need their neon signs") Neon tubes (CityDressing.cpp): unlit, the
# vertex colour times Bright; a few letters buzz and drop out now and then, each sign its own phase.
NEON = NOISE + r"""
float3 c=VC.rgb;
float2 cell=floor(P.xy/45.)+floor(P.z/45.)*7.;float h=F.H(cell);
float sig=F.H(floor(P.xy/600.)+3.);
float buzz=h>.965?step(.35,frac(T*(3.+h*9.)+h*17.))*step(.2,F.N(float2(T*2.3,h*40.))):1.;   // the odd failing letter
float hum=.94+.06*sin(T*(50.+sig*30.)+sig*6.);
return (c*1.1+float3(.08,.08,.08))*Bright*buzz*hum;
"""


def neon(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, NEON, {'VC': vc, 'P': node(m, unreal.MaterialExpressionWorldPosition), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 16.)})
    out(c, P.MP_EMISSIVE_COLOR)


# (2026-12-10, "we still need the autumnal city trees") The maples' leaves: each card a cluster of 4 x 4 places, most holding a
# leaf of ambientCG's CC0 LeafSet028 (a 4 x 4 atlas of autumn maple leaves), picked, turned and shaded by the card's seed
# (vertex R, G) and the place; some places left empty so the crown is broken. Two-sided foliage, masked.
LEAF = NOISE + r"""
float2 q=UV*4.;float2 id=floor(q);float2 f=frac(q)-.5;
float2 sd=VC.rg*255.;
float h=F.H(id+sd*1.3),h2=F.H(id*1.7+sd+5.),h3=F.H(id+sd*.7+11.);
float keep=step(.28,h);
float a=h2*6.2832;float ca=cos(a),sa=sin(a);
f+=(float2(h3,h)-.5)*.25;
float2 r=float2(f.x*ca-f.y*sa,f.x*sa+f.y*ca)*lerp(1.05,1.35,h3)+.5;
float inside=step(0.,r.x)*step(r.x,1.)*step(0.,r.y)*step(r.y,1.);
float idx=floor(F.H(id+sd*2.1+3.)*15.99);float2 cell=float2(fmod(idx,4.),floor(idx/4.));
float2 auv=(cell+saturate(r))/4.;
// (2026-12-12, "the leaves ... are glitchy") gradients from the continuous UV, turned and scaled as the leaf is: the frac'd
// atlas UV jumps at every cell edge, which picked the smallest mip there and drew flickering specks and seams
float sc=lerp(1.05,1.35,h3)*.25;float2 qx=ddx(q),qy=ddy(q);
float2 gx=float2(qx.x*ca-qx.y*sa,qx.x*sa+qx.y*ca)*sc,gy=float2(qy.x*ca-qy.y*sa,qy.x*sa+qy.y*ca)*sc;
float op=Texture2DSampleGrad(Op,OpSampler,auv,gx,gy).r*inside*keep;
float3 raw=Texture2DSampleGrad(Col,ColSampler,auv,gx,gy).rgb;float3 col=raw;
// a card's leaves toward red, or toward ochre, a few still green-gold; darker under the crown
float3 warm=lerp(float3(1.1,.75,.6),float3(1.,1.,.7),F.H(sd));
col*=warm*lerp(.55,1.,saturate(VC.b*1.4))*Dim;
// (2026-12-10, the planters) vertex alpha picks the plant: 255 autumn maple (above), ~150 autumn mums (the leaf's shape, packed
// and small, in one of rust, gold, burgundy or cream by G), ~60 evergreen (the leaf's light, deep green, densely kept)
float lum=dot(raw,float3(.3,.59,.11));
if(VA<.8){
 if(VA>.4){float k=floor(VC.g*3.99);
  float3 mum=k<1.?float3(.75,.22,.06):k<2.?float3(.95,.62,.1):k<3.?float3(.42,.04,.08):float3(.9,.82,.62);
  col=mum*lerp(.8,1.5,lum*2.)*Dim;op=Texture2DSampleGrad(Op,OpSampler,auv,gx,gy).r*inside*step(.1,h);}
 else{col=float3(.09,.3,.1)*lerp(.6,1.6,lum*2.)*lerp(.7,1.1,F.H(id+sd))*Dim;
  op=Texture2DSampleGrad(Op,OpSampler,auv,gx,gy).r*inside*step(.12,h);}
}
Mask=op;
return col;
"""


def leaf(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('two_sided', True)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, LEAF, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'VC': vc, 'VA': (vc, 'A'), 'Dim': scalar(m, 'Dim', .7),
                         'Col': tobj(m, atlas('LeafSet028_2K-PNG_Color.png', 'T_LeafSet028_Color', 'color')),
                         'Op': tobj(m, atlas('LeafSet028_2K-PNG_Opacity.png', 'T_LeafSet028_Opacity', 'opacity'), mask=True)},
               extra=[('Mask', F1)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_OPACITY_MASK, 'Mask'); out(const(m, .45), P.MP_ROUGHNESS)
    sub = custom(m, 'return C*float3(.55,.3,.08);', {'C': c})
    out(sub, P.MP_SUBSURFACE_COLOR)


# (2026-12-10, "graffiti here and there") Tags (ambientCG's CC0 GraffitiSet001, a 4 x 4 atlas; CityDressing.cpp picks the cell
# by UV): sprayed paint, worn away in patches by the weather and scrubbed back on some (vertex R), wet.
GRAFFITI = NOISE + r"""
float op=Texture2DSample(Op,OpSampler,UV).r;
float3 col=Texture2DSample(Col,ColSampler,UV).rgb;
float wear=F.B(P.xy/37.+P.z/29.)*.7+F.N((P.xy+P.z)/6.)*.3;
float scrub=VC.r;   // 0 fresh .. 1 scrubbed half away
Mask=op*smoothstep(.15+scrub*.35,.4+scrub*.35,wear);
Rough=.35;
return col*lerp(.75,.45,scrub)*Dim;
"""


def graffiti(m):
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, GRAFFITI, {'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'VC': vc, 'P': node(m, unreal.MaterialExpressionWorldPosition),
                             'Dim': scalar(m, 'Dim', .8),
                             'Col': tobj(m, atlas('GraffitiSet001_2K-PNG_Color.png', 'T_GraffitiSet001_Color', 'color')),
                             'Op': tobj(m, atlas('GraffitiSet001_2K-PNG_Opacity.png', 'T_GraffitiSet001_Opacity', 'opacity'), mask=True)},
               extra=[('Mask', F1), ('Rough', F1)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_OPACITY_MASK, 'Mask'); out(c, P.MP_ROUGHNESS, 'Rough'); out(const(m, .5), P.MP_SPECULAR)


for name, fn in (('M_CityStreet', street), ('M_CitySky', sky), ('M_CityRain', rain), ('M_CityVoid', void), ('M_CityFar', far), ('M_CityCar', car), ('M_CitySludge', sludge),
                 ('M_CityNeon', neon), ('M_CityLeaf', leaf), ('M_CityGraffiti', graffiti)):
    material(name, fn)
unreal.log('CHUCK_CITY_ASSETS_DONE')
