"""The way home's materials (Claude, 2027-01-01; HomeVortex.cpp, WorldHeal.cpp). The user: worlds "with astral gaps being repaired",
and "close ups of astral effects swirling around Chuck/Chuck flying through this reality warping vortex ... really visually stunning".
Run: UnrealEditor-Cmd <uproject> -ExecutePythonScript=Tools/create_home_assets.py   (CHUCK_HOME_ONLY=a,b for some of them)

/Game/Art/Home:
  M_HomeThroat      unlit: the vortex's far wall, seen from inside. UV.x round it, UV.y along it (10 m a unit), Phase = how far it has run.
  M_HomeVeil        additive: two nearer walls of torn light inside it, the same space.
  M_HomeRibbon      additive: the ribbons that wind round him. UV.x along, UV.y across; VC the colour, its alpha the strength.
  M_HomeShard       unlit: a splinter of glass with a world in it (Tex), its edges oil and light. UV the picture, UV1.x 1 at the edge; alpha = shown.
  M_HomeWindow      translucent card: a rent with a film in it (Tex), grown by Open. UV 0..1.
  M_HomeWarp        post process: the picture itself drawn round and outward from Centre (Twist, Zoom, Chroma, Ripple).
  M_WorldRentGround deferred decal: a chasm in real ground with the Astral under it, closing by Heal; Scar the seam's light afterwards.
  M_WorldRentAir    translucent card: the same rent in the air or on a wall.
  M_WorldWave       deferred decal: the ring of light that runs out over the land when it is whole (Run 0..1).
"""
import os
import unreal

DEST = '/Game/Art/Home'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools(); ASSETS = unreal.EditorAssetLibrary; LIB = unreal.MaterialEditingLibrary
ASSETS.make_directory(DEST)
ONLY = [n.strip() for n in os.environ.get('CHUCK_HOME_ONLY', '').split(',') if n.strip()]
P = unreal.MaterialProperty; BM = unreal.BlendMode
F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1; F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def node(m, cls, **props):
    n = LIB.create_material_expression(m, cls)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n


def link(a, b, pin_b, pin_a=''):
    if not LIB.connect_material_expressions(a, pin_a, b, pin_b): raise RuntimeError(f'Material link failed: {pin_a} -> {pin_b}')


def out(e, prop, pin=''):
    if not LIB.connect_material_property(e, pin, prop): raise RuntimeError(f'Material output failed: {prop}')


def scalar(m, name, v): return node(m, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)
def vector(m, name, v): return node(m, unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*v))
def const(m, v): return node(m, unreal.MaterialExpressionConstant, r=v)
def uv(m, i=0): return node(m, unreal.MaterialExpressionTextureCoordinate, coordinate_index=i)
def time(m): return node(m, unreal.MaterialExpressionTime)
def vc(m): return node(m, unreal.MaterialExpressionVertexColor)
def picture(m, name='Tex'): return node(m, unreal.MaterialExpressionTextureObjectParameter, parameter_name=name, texture=unreal.load_asset('/Engine/EngineResources/Black'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)


def view(m):   # from the eye to the surface
    s = node(m, unreal.MaterialExpressionSubtract); link(node(m, unreal.MaterialExpressionWorldPosition), s, 'A'); link(node(m, unreal.MaterialExpressionCameraPositionWS), s, 'B'); return s


def custom(m, code, inputs, result=F3, extra=()):
    c = node(m, unreal.MaterialExpressionCustom, output_type=result); pins = []
    for k in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', k); pins.append(i)
    c.set_editor_property('inputs', pins); more = []
    for k, t in extra: o = unreal.CustomOutput(); o.set_editor_property('output_name', k); o.set_editor_property('output_type', t); more.append(o)
    c.set_editor_property('additional_outputs', more); c.set_editor_property('code', code)
    for k, v in inputs.items():
        a, pin = v if isinstance(v, tuple) else (v, ''); link(a, c, k, pin)
    return c


def material(name, build):
    if ONLY and name not in ONLY: return
    mat = unreal.load_asset(f'{DEST}/{name}') if ASSETS.does_asset_exist(f'{DEST}/{name}') else None
    if mat: LIB.delete_all_material_expressions(mat)
    else: mat = TOOLS.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    build(mat); LIB.recompile_material(mat); ASSETS.save_loaded_asset(mat, only_if_is_dirty=False); unreal.log(f'CHUCK_HOME_MATERIAL {name}')


def unlit(m, blend=None):
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    if blend is not None: m.set_editor_property('blend_mode', blend); m.set_editor_property('use_translucency_vertex_fog', False)


NOISE = r'''
struct Fn
{
    float H(float2 i){float3 p=frac(float3(i.xyx)*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
    float H3(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
    float N(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y);}
    float J(float2 p){float2 i=floor(p);float f=frac(p.x);return lerp(H(i),H(i+float2(1,0)),f);}   // straight from point to point: a break, not a wave
    float N3(float3 p){float3 i=floor(p),f=frac(p);f=f*f*(3-2*f);
        return lerp(lerp(lerp(H3(i),H3(i+float3(1,0,0)),f.x),lerp(H3(i+float3(0,1,0)),H3(i+float3(1,1,0)),f.x),f.y),
                    lerp(lerp(H3(i+float3(0,0,1)),H3(i+float3(1,0,1)),f.x),lerp(H3(i+float3(0,1,1)),H3(i+1),f.x),f.y),f.z);}
    float B(float2 p){return N(p)*.5+N(p*2.03+7.1)*.3+N(p*4.01+3.3)*.2;}
    float B3(float3 p){return N3(p)*.52+N3(p*2.03+7.1)*.29+N3(p*4.01+3.3)*.19;}
    float star(float2 p,float r,float T){float2 c=floor(p),f=p-c;float2 o=float2(H(c),H(c+9.))*.7+.15;float k=H(c+57.),b=H(c+31.);return step(.6,k)*smoothstep(r*(.4+b),0.,length(f-o))*(.65+.35*sin(T*(.6+b*1.7)+k*40.));}
    float3 film(float p){return .5+.5*cos(p+float3(0,2.1,4.2));}   // the oil
    float3 space(float3 d,float T)   // the Astral, by direction
    {
        float3 q=d*3.1;float n=B3(q+float3(T*.01,0,0)),b=B3(q*2.1+n*2.+11.),v=pow(saturate(1.-abs(B3(q*1.3+b*1.6)*2.-1.)),7.);
        float cl=smoothstep(.38,.72,n*.65+b*.4);float3 c=lerp(float3(.004,.006,.03),float3(.16,.05,.34),cl);c=lerp(c,float3(.03,.17,.36),smoothstep(.45,.75,b)*cl);c+=float3(.34,.2,.66)*v*(.25+cl)*.8;
        float3 a=abs(d);float2 f=a.x>a.y&&a.x>a.z?d.yz/a.x+sign(d.x)*5.:a.y>a.z?d.xz/a.y+sign(d.y)*7.+20.:d.xy/a.z+sign(d.z)*9.+40.;
        return c+(star(f*64.,.08,T)*.7+star(f*27.+3.7,.06,T)*1.6+star(f*10.+9.1,.035,T)*3.)*float3(.78,.86,1.);
    }
};
Fn F;
'''

# ------------------------------------------------------------------------- the vortex
# The wall: torn light drawn out along the way it runs and wound round.
THROAT = NOISE + r'''
float ang=UV.x*6.2831853;float x=UV.y;float3 L=float3(x*1000.,0,0);float tw=ang+x*Twist+Phase*.22;
float2 rim=float2(cos(tw),sin(tw));float z=x*.34-Phase;
float3 q=float3(rim*1.25,z*.8);float3 w=float3(F.B3(q*.9),F.B3(q*.9+19.),F.B3(q*.8+41.))-.5;
float n=F.B3(q*float3(1.1,1.1,.8)+w*2.3),b=F.B3(q*float3(2.7,2.7,1.2)+w*2.6+7.),d=F.B3(q*float3(7.,7.,2.6)+w*3.);
float cl=smoothstep(.40,.70,n*.72+b*.34),lit=smoothstep(.50,.86,n*.6+b*.5),deep=smoothstep(.3,.62,b);
float ridge=pow(saturate(1.-abs(F.B3(q*float3(1.7,1.7,.7)+w*2.9+3.)*2.-1.)),11.);
// dark gulfs, lit cloud, its crests catching the far light, oil in them here and there
float3 c=float3(.0015,.0012,.007)+ColA.rgb*(.035+.34*cl*cl*(.35+.9*d))+ColB.rgb*lit*lit*(.3+.9*d)*.62+F.film(n*8.+z*.8+tw)*ColB.rgb*lit*.16;
c+=lerp(ColB.rgb,ColC.rgb,.4)*ridge*(.12+1.1*cl)*.9;c*=.35+.75*deep;
// stars in the gulfs
c+=(F.star(float2(tw*28.,z*17.),.07,T)+F.star(float2(tw*11.+3.,z*7.),.05,T)*2.)*(1.-cl)*float3(.8,.88,1.)*.8;
float streak=pow(F.N(float2(tw*15.,z*.5)),14.)*5.+pow(F.N(float2(tw*33.+5.,z*.8)),20.)*9.;c+=lerp(ColB.rgb,ColC.rgb,.3)*streak*Rush*.34;
float fork=pow(saturate(1.-abs(F.B3(float3(rim*2.6,z*1.4)+w*4.5+floor(Phase*3.)*7.)*2.-1.)),60.);c+=lerp(ColC.rgb,float3(.75,.82,1.),.3)*fork*Bolt*3.2;
c*=1.25/(1.25+max(c.r,max(c.g,c.b)));c*=1.5;   // (held below white, so its colours stay)
float far=saturate((abs(L.x)-5000.)/25000.);c=lerp(c,ColA.rgb*.34+ColC.rgb*.1,pow(far,1.4)*.55)+(L.x>0.?lerp(ColB.rgb,ColC.rgb,far)*(pow(far,7.)*Core+pow(far,2.5)*.3):ColA.rgb*pow(far,2.)*.3);
return c*Bright;
'''
VEIL = NOISE + r'''
float ang=UV.x*6.2831853;float x=UV.y;float3 L=float3(x*1000.,0,0);float tw=ang+x*Twist*1.6+Phase*.4;float2 rim=float2(cos(tw),sin(tw));float z=x*.5-Phase*1.5;
float3 q=float3(rim*1.9,z);float w=F.B3(q)-.5;float n=F.B3(q*float3(1.6,1.6,.8)+w*3.);float band=smoothstep(.56,.8,n);
float fil=pow(saturate(1.-abs(F.B3(q*float3(2.1,2.1,.6)+w*3.4+5.)*2.-1.)),16.);
float3 c=lerp(ColA.rgb,F.film(n*9.+tw*2.)*ColB.rgb,.5)*band*band*.3+lerp(ColB.rgb,ColC.rgb,.35)*fil*.38*smoothstep(.46,.66,n);
float ends=smoothstep(200.,1500.,length(V))*saturate(1.-abs(L.x)/16000.);return c*ends*Bright;
'''
RIBBON = NOISE + r'''
float y=abs(UV.y*2.-1.);float n=F.B(float2(UV.x*3.-Phase*1.3,UV.y*2.2)),f=F.N(float2(UV.x*9.-Phase*2.6,UV.y*13.));
float body=pow(1.-y,1.4)*(.35+.9*smoothstep(.3,.8,n)),thread=pow(f,6.)*(1.-y)*1.3,hot=exp(-y*y*90.)*.75;
float3 c=lerp(VC.rgb,F.film(UV.x*5.+n*6.-Phase)*1.15,.4)*(body*.5+thread)+lerp(VC.rgb,1.,.3)*hot*(.3+n);
return c*VA*Bright;
'''
SHARD = NOISE + r'''
float e=UV1.x;float2 g=float2(F.N(UV*3.+Seed),F.N(UV*3.+Seed+7.))-.5;float fr=pow(1.-abs(dot(normalize(N),normalize(V))),3.);
float2 q=saturate(UV+g*.03);float3 c=float3(Texture2DSample(Tex,TexSampler,q+float2(.004,0)).r,Texture2DSample(Tex,TexSampler,q).g,Texture2DSample(Tex,TexSampler,q-float2(.004,0)).b)*1.5;
c+=F.film(UV.x*7.+UV.y*5.+T+Seed)*(.06+.6*fr);c+=lerp(float3(1.,.8,.5),F.film(UV.y*9.+T),.5)*pow(e,7.)*4.;return c*VA;
'''
WARP = r'''
float2 uv=GetDefaultSceneTextureUV(Parameters,14);float4 mm=GetSceneTextureUVMinMax(14);float2 lo=mm.xy+.0005,hi=mm.zw-.0005;float2 span=hi-lo;
float2 p=(uv-lo)/span-Centre.xy;p.x*=Aspect;float r=length(p);float k=smoothstep(.16,.85,r);
float fall=smoothstep(1.02,.45,r);float a=Twist*k*fall*1.6,s=sin(a),co=cos(a);float rip=Ripple*sin(r*26.-Phase*9.)*k;float3 c=0;
float j=frac(sin(dot(uv,float2(12.9898,78.233)))*43758.5453);
for(int i=0;i<9;i++){float t=(i+j)/9.;float z=1.-Zoom*k*t+rip*.03;float2 o=float2(p.x*co-p.y*s,p.x*s+p.y*co)*z;
 float3 m;for(int h=0;h<3;h++){float2 u=o*(1.+Chroma*k*(h-1));u.x/=Aspect;m[h]=SceneTextureLookup((1.-abs(1.-fmod(abs(u+Centre.xy),2.)))*span+lo,14,false)[h];}c+=m;}
return c/9.;
'''


def tube(m):
    return {'UV': uv(m), 'T': time(m), 'Phase': scalar(m, 'Phase', 0.), 'Twist': scalar(m, 'Twist', .35), 'Bright': scalar(m, 'Bright', 1.),
            'ColA': vector(m, 'ColA', (.35, .1, .95, 1)), 'ColB': vector(m, 'ColB', (.3, .75, 1., 1))}


def throat(m):
    unlit(m); i = tube(m); i.update({'Rush': scalar(m, 'Rush', .5), 'Bolt': scalar(m, 'Bolt', 0.), 'Core': scalar(m, 'Core', 3.), 'ColC': vector(m, 'ColC', (1., .8, .55, 1))})
    out(custom(m, THROAT, i), P.MP_EMISSIVE_COLOR)


def veil(m): unlit(m, BM.BLEND_ADDITIVE); i = tube(m); i['V'] = view(m); i['ColC'] = vector(m, 'ColC', (1., .8, .6, 1)); out(custom(m, VEIL, i), P.MP_EMISSIVE_COLOR)


def ribbon(m):
    unlit(m, BM.BLEND_ADDITIVE); v = vc(m)
    out(custom(m, RIBBON, {'UV': uv(m), 'VC': v, 'VA': (v, 'A'), 'Phase': scalar(m, 'Phase', 0.), 'Bright': scalar(m, 'Bright', 1.6)}), P.MP_EMISSIVE_COLOR)


def shard(m):
    unlit(m); v = vc(m)
    out(custom(m, SHARD, {'UV': uv(m), 'UV1': uv(m, 1), 'N': node(m, unreal.MaterialExpressionVertexNormalWS), 'V': view(m), 'VA': (v, 'A'), 'T': time(m), 'Seed': scalar(m, 'Seed', 0.), 'Tex': picture(m)}), P.MP_EMISSIVE_COLOR)


def warp(m):
    m.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS); m.set_editor_property('blendable_location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    keep = node(m, unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    c = custom(m, WARP, {'Keep': (keep, 'Color'), 'Centre': vector(m, 'Centre', (.5, .5, 0, 0)), 'Aspect': scalar(m, 'Aspect', 1.7778), 'Twist': scalar(m, 'Twist', 0.), 'Zoom': scalar(m, 'Zoom', 0.), 'Chroma': scalar(m, 'Chroma', 0.), 'Ripple': scalar(m, 'Ripple', 0.), 'Phase': scalar(m, 'Phase', 0.)})
    out(c, P.MP_EMISSIVE_COLOR)


# ------------------------------------------------------------------------- the rents
# x along it -1..1, y across in the same unit. Heal shuts it from its two ends to its middle.
RENT = NOISE + r'''
struct Rn{
 float Wd;float Wv;
 float mid(Fn F,float x,float s){return Wv*(.30*(F.J(float2(x*3.1+s,s))-.5)+.11*(F.J(float2(x*9.+s,s+3.))-.5)+.04*(F.J(float2(x*27.,s+5.))-.5));}
 float open(float x,float H){return smoothstep(0.,.36,(1.-H)*1.36-abs(x));}
 float half_(Fn F,float x,float s,float H,float up){return Wd*pow(saturate(1.-x*x),.62)*(.34+.8*F.J(float2(x*4.3+s*1.7,s+up*11.))+.3*F.J(float2(x*15.,s+up*17.)))*open(x,H);}
 float d(Fn F,float2 p,float s,float H){float e=p.y-mid(F,p.x,s);return abs(e)-half_(F,p.x,s,H,step(0.,e));}
};
Rn R;R.Wd=Wide;R.Wv=Wave;
'''
GROUND = RENT + r'''
float2 p=float2(UV.x*2.-1.,(UV.y*2.-1.)*Aspect);float s=Seed;float e=R.d(F,p,s,Heal);float3 vd=normalize(V);
float2 run=float2(dot(vd,AxisU.xyz),dot(vd,AxisV.xyz));float dn=max(.07,abs(dot(vd,AxisN.xyz)));run/=dn;
float op=R.open(p.x,Heal);float3 c=0;float in_=1.-smoothstep(-.002,.003,e);
if(e<.003)
{   // down the broken edge, until the eye passes out under the land
 float hit=1.;for(int i=1;i<=44;i++){float t=i/44.;if(R.d(F,p+run*Deep*t*t,s,Heal)>0.){hit=t*t;break;}}
 float2 w=p+run*Deep*hit;float st=F.B(float2(w.x*26.+w.y*9.,hit*13.))*.7+.3*F.N(w*90.);
 float3 rock=Earth.rgb*(.25+.9*st)*exp(-hit*3.2)*.5+float3(.55,.3,1.)*exp(-hit*9.)*.5+float3(.18,.1,.5)*(1.-hit)*.3;
 c=hit<1.?rock:F.space(vd,T)*Glow;c+=F.space(vd,T)*Glow*.16;
}
float film=F.B(p*7.+T*.1);float3 oil=F.film(film*10.+p.x*6.-T*.7);
float rim=exp(-abs(e)/.006),halo=exp(-max(e,0.)/.045)*step(0.,e);
float2 g=p*11.+s;float d1=9.,d2=9.;float2 gi=floor(g);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float2 q=gi+float2(x,y);float l=length(g-q-float2(F.H(q),F.H(q+5.1))*.9);if(l<d1){d2=d1;d1=l;}else d2=min(d2,l);}
float crack=exp(-(d2-d1)*34.)*exp(-max(e,0.)/.13)*step(0.,e)*smoothstep(.2,.7,F.N(p*9.+3.));
float scar=exp(-abs(p.y-R.mid(F,p.x,s))/.007)*(1.-op)*smoothstep(1.,.86,abs(p.x));
c+=(lerp(oil,float3(1.,.82,.55),.45)*rim*1.9*op+lerp(oil,float3(.6,.35,1.),.6)*halo*.35*op+oil*crack*1.3*op+float3(1.,.78,.42)*scar*Scar*7.)*Glow;
Op=saturate(in_+rim*op+halo*.42*op+crack*.85*op+scar*Scar)*smoothstep(1.,.97,abs(UV.y*2.-1.));Hole=saturate(in_+rim*op);
return c;
'''
AIR = RENT + r'''
float2 p=float2(UV.x*2.-1.,(UV.y*2.-1.)*Aspect);float s=Seed;float2 soft=float2(F.N(p*6.+T*.25),F.N(p*6.+9.-T*.2))-.5;
float e=R.d(F,p+soft*.035,s,Heal),op=R.open(p.x,Heal);float3 vd=normalize(V);float in_=1.-smoothstep(-.006,.004,e);
float3 c=F.space(vd,T)*Glow*(1.+.8*exp(e/.05));float film=F.B(p*5.+T*.12+soft);float3 oil=F.film(film*11.+p.x*5.-T*.8);
float rim=exp(-abs(e)/.008),halo=exp(-max(e,0.)/.07)*step(0.,e);float ray=pow(F.N(float2(p.x*23.+T*.3,floor(T*1.5)*3.)),4.)*exp(-max(e,0.)/.2)*step(0.,e);
float scar=exp(-abs(p.y-R.mid(F,p.x,s))/.009)*(1.-op)*smoothstep(1.,.86,abs(p.x));
c=c*in_+(lerp(oil,float3(1.,.84,.6),.45)*rim*2.6*op+lerp(oil,float3(.62,.4,1.),.55)*(halo*.55+ray*.22)*op*smoothstep(1.,.8,abs(p.x))+float3(1.,.8,.45)*scar*Scar*8.)*Glow;
Op=saturate(in_+rim*op+(halo*.5+ray*.14)*op*smoothstep(1.,.8,abs(p.x))+scar*Scar)*smoothstep(1.,.95,abs(UV.y*2.-1.))*smoothstep(1.,.98,abs(UV.x*2.-1.));return c/max(Op,.05);
'''
WINDOW = RENT.replace('R.Wd=Wide', 'R.Wd=1.') + r'''
float2 p=float2(UV.x*2.-1.,(UV.y*2.-1.));float2 soft=float2(F.N(p*5.+T*.3),F.N(p*5.+9.-T*.25))-.5;
float a=atan2(p.y,p.x);float r=length(p*float2(1.,1.15));float jag=.16*(F.J(float2(a*4.6+40.,3.))-.5)+.07*(F.J(float2(a*13.+40.,8.))-.5);
float e=r-Open*(1.+jag)+.05*soft.x*saturate(1.2-Open);float in_=1.-smoothstep(-.012,.004,e);float2 q=(ScreenFill>0.?UV:UV)+soft*.03*exp(e/.06);
float3 c=Texture2DSample(Tex,TexSampler,q).rgb*Gain;float3 oil=F.film(F.B(p*5.+T*.15)*11.+a*3.-T);
float rim=exp(-abs(e)/.012),halo=exp(-max(e,0.)/.1)*step(0.,e);float ray=pow(F.N(float2(a*9.+T*.2,T*.6)),3.)*exp(-max(e,0.)/.35)*step(0.,e);
c=c*in_+lerp(oil,float3(1.,.86,.62),.5)*rim*4.+lerp(oil,float3(1.,.8,.55),.5)*(halo*.8+ray*.9);
Op=saturate(in_+rim+halo*.55+ray*.4)*smoothstep(1.,.93,max(abs(p.x),abs(p.y)))*smoothstep(0.,.05,Open);return c/max(Op,.05);
'''
WAVE = NOISE + r'''
float2 p=UV*2.-1.;float r=length(p);float n=F.B(p*9.)-.5;float w=.05+.05*Run;float d=r-Run+.06*n;
float ring=exp(-d*d/(w*w*.18)),tail=exp(-max(-d,0.)/.22)*step(d,0.)*.13;float v=pow(saturate(1.-abs(F.B(p*23.+n)*2.-1.)),6.);
float k=(ring+tail*(.3+1.6*v))*pow(saturate(1.-Run),.7)*smoothstep(1.,.9,r);Op=saturate(k);return lerp(Tint.rgb,float3(1.,.9,.7),ring*.6)*k*Glow;
'''


def rent(m, code, extra, more):
    i = {'UV': uv(m), 'V': view(m), 'T': time(m), 'Seed': scalar(m, 'Seed', 1.), 'Heal': scalar(m, 'Heal', 0.), 'Scar': scalar(m, 'Scar', 0.), 'Aspect': scalar(m, 'Aspect', .5), 'Wide': scalar(m, 'Wide', .2), 'Wave': scalar(m, 'Wave', 1.), 'Glow': scalar(m, 'Glow', 1.)}
    i.update(more); return custom(m, code, i, extra=extra)


def decal(m):
    m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL); m.set_editor_property('blend_mode', BM.BLEND_TRANSLUCENT)


def rent_ground(m):
    decal(m); c = rent(m, GROUND, [('Op', F1), ('Hole', F1)], {'Deep': scalar(m, 'Deep', .16), 'AxisU': vector(m, 'AxisU', (1, 0, 0, 0)), 'AxisV': vector(m, 'AxisV', (0, 1, 0, 0)), 'AxisN': vector(m, 'AxisN', (0, 0, 1, 0)), 'Earth': vector(m, 'Earth', (.3, .22, .16, 1))})
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op'); black = node(m, unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(.004, .003, .008, 1)); out(black, P.MP_BASE_COLOR); out(const(m, 1.), P.MP_ROUGHNESS); out(const(m, 0.), P.MP_SPECULAR)


def rent_air(m):
    unlit(m, BM.BLEND_TRANSLUCENT); c = rent(m, AIR, [('Op', F1)], {}); out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


def window(m):
    unlit(m, BM.BLEND_TRANSLUCENT)
    c = custom(m, WINDOW, {'UV': uv(m), 'T': time(m), 'Open': scalar(m, 'Open', .5), 'Gain': scalar(m, 'Gain', 1.), 'ScreenFill': scalar(m, 'ScreenFill', 0.), 'Wide': scalar(m, 'Wide', 1.), 'Wave': scalar(m, 'Wave', 1.), 'Tex': picture(m)}, extra=[('Op', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


def wave(m):
    decal(m); c = custom(m, WAVE, {'UV': uv(m), 'Run': scalar(m, 'Run', 0.), 'Glow': scalar(m, 'Glow', 1.1), 'Tint': vector(m, 'Tint', (1., .75, .4, 1))}, extra=[('Op', F1)])
    out(c, P.MP_EMISSIVE_COLOR); out(c, P.MP_OPACITY, 'Op')


for name, fn in (('M_HomeThroat', throat), ('M_HomeVeil', veil), ('M_HomeRibbon', ribbon), ('M_HomeShard', shard), ('M_HomeWarp', warp), ('M_HomeWindow', window),
                 ('M_WorldRentGround', rent_ground), ('M_WorldRentAir', rent_air), ('M_WorldWave', wave)): material(name, fn)
unreal.log('CHUCK_HOME_ASSETS done')
