"""The rainy city's materials (Claude, 2026-12-08; docs/regions/CITY.md): the arrival street the throw lands in, and the throw's
flight between worlds. No textures: every pattern is drawn in the shader, so nothing has to be downloaded.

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

# P world position (cm), N the world normal: the street is built unturned in its own frame, so world axes are its axes.
STREET = NOISE + r'''
float3 n=normalize(N);
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;
float3 base=tint;float rough=.6;float metal=0.;float3 glow=0;float3 bend=0;float wet=Wet;
float up=saturate(n.z);
float3 t1=normalize(abs(n.z)>.9?float3(1,0,0):cross(float3(0,0,1),n)),t2=normalize(cross(n,t1));float2 fp=float2(dot(P,t1),dot(P,t2));
if(kind<.5){ // asphalt: fine grain, patched, cracked; puddles in the low spots, ringing with drops
 float g=F.N(P.xy/3.)*.5+F.N(P.xy/.9)*.5;float patch=smoothstep(.55,.6,F.B(P.xy/900.));
 base=lerp(float3(.075,.075,.08),float3(.13,.13,.135),g)*lerp(1.,.75,patch)*tint*2.;
 float crack=(1.-smoothstep(.0,.004,abs(F.B(P.xy/260.)-.5)))*smoothstep(.62,.72,F.N(P.xy/170.+5.));base*=1.-crack*.35;
 float pud=smoothstep(.56,.62,F.B(P.xy/480.+3.1));
 rough=lerp(.42,.02,pud);base*=lerp(1.,.55,pud);
 // rings: a few drops a square metre, each a ring spreading for .6 s
 float2 q=P.xy/35.;float2 id=floor(q);float2 c=id+float2(F.H(id),F.H(id+7.))*.8+.1;float ph=frac(T*1.3+F.H(id+3.));
 float r=length(q-c);float ring=exp(-pow((r-ph*.9)*14.,2.))*(1.-ph)*pud;
 bend=float3(normalize(q-c+.0001)*ring*.5,0);}
else if(kind<1.5){ // concrete slabs, 150 cm, the joints dark and wet; leaves in a few
 float2 q=P.xy/150.;float2 id=floor(q),f=frac(q);float jn=min(min(f.x,1-f.x),min(f.y,1-f.y))*150.;float j=smoothstep(.6,2.2,jn);
 float h=F.H(id);
 base=lerp(float3(.33,.33,.32),float3(.45,.44,.42),h)*lerp(.85,1.05,F.B(P.xy/40.))*tint*lerp(.4,1.,j);
 rough=lerp(.12,.4,j*F.N(P.xy/90.));
 if(up>.5){ // fallen maple leaves: red, orange, amber stars stuck flat
  float2 l=P.xy/22.;float2 li=floor(l);float lh=F.H(li+11.);float2 lf=frac(l)-.5-float2(F.H(li+2.)-.5,F.H(li+4.)-.5)*.5;
  float a=atan2(lf.y,lf.x)+lh*6.;float rr=length(lf);float shape=.15+.035*cos(a*5.)+.02*cos(a*2.);
  float leaf=(lh>.972)*(1.-smoothstep(shape-.02,shape,rr));
  float3 lc=lh>.99?float3(.26,.05,.02):lh>.981?float3(.3,.12,.03):float3(.24,.16,.05);
  base=lerp(base,lc,leaf);rough=lerp(rough,.3,leaf);}}
else if(kind<2.5){ // brick: 23 x 7.6 cm courses with 1 cm joints; each brick its own shade; grime low, wet streaks running down
 float2 q=float2(fp.x/24.,fp.y/8.6);q.x+=.5*fmod(floor(q.y),2.);float2 id=floor(q),f=frac(q);
 float jn=min(min(f.x,1-f.x)*24.,min(f.y,1-f.y)*8.6);float j=smoothstep(.4,1.2,jn);
 float h=F.H(id+tint.g*17.);
 float3 bc=lerp(float3(.42,.16,.1),float3(.6,.28,.17),h)*lerp(.75,1.1,F.N(id*.37));
 base=lerp(float3(.32,.31,.29),bc,j)*tint*1.6;
 float streak=F.N(float2(fp.x/18.,fp.y/400.));base*=lerp(1.,.7,smoothstep(.5,.8,streak));
 base*=lerp(.65,1.,saturate(P.z/250.));
 rough=lerp(.85,.45,smoothstep(.45,.8,streak));}
else if(kind<3.5){ // dressed stone: pale blocks 120 x 60, fine joints, weathered darker low and in streaks
 float2 q=fp/float2(120.,60.);q.x+=.5*fmod(floor(q.y),2.);float2 id=floor(q),f=frac(q);
 float jn=min(min(f.x,1-f.x)*120.,min(f.y,1-f.y)*60.);float j=smoothstep(.3,1.,jn);
 float h=F.H(id+tint.r*9.);
 base=float3(.62,.6,.56)*tint*lerp(.88,1.05,h)*lerp(.6,1.,j)*lerp(.85,1.,F.B(fp/50.));
 float streak=F.N(float2(fp.x/30.,fp.y/600.));base*=lerp(1.,.78,smoothstep(.5,.85,streak));
 rough=lerp(.7,.35,smoothstep(.4,.8,streak));}
else if(kind<4.5){ // metal: painted, worn through to rust
 float w=F.B(P.xy/14.+P.z/11.);float rust=smoothstep(.6,.75,w);
 base=lerp(tint,float3(.28,.12,.05),rust);metal=lerp(.55,.2,rust);rough=lerp(.32,.8,rust);}
else if(kind<5.5){ // windows: UV.x columns, UV.y floors; frames, glass, a lit room behind about half of them
 float2 id=floor(UV),f=frac(UV);
 float fr=step(.12,f.x)*step(f.x,.88)*step(.16,f.y)*step(f.y,.86);
 float h=F.H(id+tint.b*31.);float lit=step(1.-Lit,h);
 float3 room=lerp(float3(1.,.62,.3),float3(1.,.82,.55),F.H(id+2.));
 float bl=step(.7,F.H(id+5.))*step(.55,f.y);   // some with blinds down, slatted
 room*=1.-bl*(.35+.25*step(.5,frac(f.y*28.)));
 room*=lerp(.3,1.,smoothstep(.15,.95,f.y));   // the ceiling's light; the floor in shadow
 room*=lerp(.45,1.,smoothstep(.35,.6,F.N(float2(f.x*5.+id.x*3.7,f.y*2.5+id.y*5.3))));   // the room's things against it
 float frameZ=1.-fr;
 base=lerp(float3(.03,.035,.04),tint*.5,frameZ);rough=lerp(.04,.5,frameZ);metal=fr*.0;
 glow=room*lit*fr*1.2*Glow;}
else if(kind<6.5){ // glow: lamp glass and neon
 base=tint*.2;rough=.2;glow=tint*3.*Glow;}
else if(kind<7.5){ // paint: doors, shutters, lines, signs
 base=tint*lerp(.85,1.05,F.N(P.xy/30.+P.z/25.));rough=.45;}
else if(kind<8.5){ // cardboard and wood: streaked
 float s=F.N(float2(fp.x/2.,fp.y/40.))*.6+F.N(float2(fp.x/.6,fp.y/10.))*.4;base=tint*lerp(.7,1.1,s);rough=.75;wet*=.5;}
else{ // render and plain concrete, stained in drips
 float st=F.N(float2(fp.x/25.,fp.y/300.));base=tint*lerp(.8,1.,F.B(fp/60.))*lerp(1.,.72,smoothstep(.5,.85,st));rough=.8;}
// the rain: darker, glossier, more so on what faces up
float w=wet*lerp(.6,1.,up);
base*=lerp(1.,.62,w);rough=lerp(rough,rough*.35,w);
Base=base;Rough=rough;Metal=metal;Glow3=glow;
return normalize(n+bend);
'''


def street(m):
    m.set_editor_property('tangent_space_normal', False)
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, STREET, {'P': node(m, unreal.MaterialExpressionWorldPosition), 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'VC': vc, 'VA': (vc, 'A'),
                           'UV': node(m, unreal.MaterialExpressionTextureCoordinate), 'T': node(m, unreal.MaterialExpressionTime),
                           'Wet': scalar(m, 'Wet', 1.), 'Glow': scalar(m, 'Glow', 1.), 'Lit': scalar(m, 'Lit', .45)},
               extra=[('Base', F3), ('Rough', F1), ('Metal', F1), ('Glow3', F3)])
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
return c*Bright;
'''


def sky(m):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    c = custom(m, SKY, {'D': node(m, unreal.MaterialExpressionVertexNormalWS), 'T': node(m, unreal.MaterialExpressionTime), 'Bright': scalar(m, 'Bright', 1.)})
    out(c, P.MP_EMISSIVE_COLOR)


RAIN = r'''
float across=1.-abs(UV.x-.5)*2.;float along=sin(saturate(UV.y)*3.14159);
Op=saturate(pow(across,2.)*along*.85)+VA*0.;   // (the engine Plane carries no vertex colour)
return float3(.75,.8,.9)*1.6*Bright;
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
float3 tint=VC.rgb;float d=length(P-Cam);float3 L=P-Origin.xyz;
float night=1.-Day;
float3 c=tint*lerp(.028,.42,Day);float3 glow=0;
if(kind<.5){}
else if(kind<1.5){ // windows
 float2 id=floor(UV),f=frac(UV);float2 w=fwidth(UV);float far=saturate(max(w.x,w.y)*1.6-.35);
 float chunk=F.H(floor(id/float2(5.,3.))+tint.b*51.+tint.r*7.);
 float share=Lit*lerp(.25,1.6,chunk)*lerp(.6,1.3,F.H(float2(tint.r*91.,tint.g*37.)));
 float lit=step(1.-share,F.H(id+tint.b*97.+tint.g*13.));
 float fr=step(.14,f.x)*step(f.x,.86)*step(.2,f.y)*step(f.y,.84);
 float3 room=lerp(float3(1.,.64,.32),float3(.8,.88,1.),step(.82,F.H(id+3.)));
 float g=lerp(lit*fr,saturate(share)*.47,far);
 glow=room*g*1.15*night;
 c=lerp(tint*.03,tint*.3+float3(.04,.05,.06)*(1.-far*.5)*lerp(1.,fr,1.-far),Day);}
else if(kind<2.5){glow=tint*2.6*lerp(1.,.35,Day);c=tint*lerp(.1,.6,Day);}
else if(kind<3.5){float b=step(.5,frac(T*.55+F.H(floor(L.xy/500.))));glow=float3(1.,.05,.02)*7.*b*lerp(1.,.6,Day);c=float3(.08,.01,.01);}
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



CAR = NOISE + r'''
float kind=round((VA*255.-12.)/25.);
float3 tint=VC.rgb;float3 base=tint;float rough=.4;float metal=0.;float3 glow=0;
float beads=step(.82,F.N(P.xy/1.1+P.z*.7))*saturate(N.z+.4);   // rain beaded on the upper surfaces
if(kind<.5){rough=lerp(.17,.35,beads);}
else if(kind<1.5){base=tint*.25;rough=lerp(.03,.25,beads);}
else if(kind<2.5){base=tint*.15;rough=.15;glow=tint*4.*Glow;}
else if(kind<3.5){rough=.82;}
else if(kind<4.5){metal=1.;rough=.22;}
else{rough=.62;}
Rough=rough;Metal=metal;Glow3=glow;
return base;
'''


def car(m):
    vc = node(m, unreal.MaterialExpressionVertexColor)
    c = custom(m, CAR, {'VC': vc, 'VA': (vc, 'A'), 'P': node(m, unreal.MaterialExpressionWorldPosition),
                        'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'Glow': scalar(m, 'Glow', 1.)},
               extra=[('Rough', F1), ('Metal', F1), ('Glow3', F3)])
    out(c, P.MP_BASE_COLOR); out(c, P.MP_ROUGHNESS, 'Rough'); out(c, P.MP_METALLIC, 'Metal'); out(c, P.MP_EMISSIVE_COLOR, 'Glow3')
    out(const(m, .5), P.MP_SPECULAR)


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


for name, fn in (('M_CityStreet', street), ('M_CitySky', sky), ('M_CityRain', rain), ('M_CityVoid', void), ('M_CityFar', far), ('M_CityCar', car), ('M_CitySludge', sludge)):
    material(name, fn)
unreal.log('CHUCK_CITY_ASSETS_DONE')
