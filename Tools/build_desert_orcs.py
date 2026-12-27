"""Blender 4.5.14 + MPFB 2.0.17: the Collided Desert's orcs, second build (Claude, 2026-12-27; the user: "give half the orcs
axe's instead of bones and overall make them look better, rn they look a little lumpy").

The first orc was a sculpted distance field (Tools/build_desert_creatures.py). These are the townspeople's anatomical body (CC0
MakeHuman, Tools/build_npc_humans.py imported for its kit) with an orc's build and face from the same targets, dressed in the
kit's cloth, leather and iron, and then laid joint by joint onto the temple skeleton's rig, so every clip drives them unchanged:

* SK_Orc     bare-chested: crossed harness, fur over the shoulders, a torn hide kilt, wrapped shins, dreadlocks; a great beast's
             thighbone for a club, its grip bound in leather.
* SK_OrcAxe  heavier kit: hide jerkin, one spiked iron pauldron, vambraces, an iron skullcap, torn breeches; a bearded iron axe.
* SK_OrcBow  the second without a weapon: the siege's archers and crew.

Conforming: each vertex is carried by the same bones it is weighted to, from the human rig's joints to the skeleton's (rotation
between the bones' directions, stretched along them to the new length, the girth kept). The trunk is only moved and stretched, the
feet only turned about the vertical, so soles stay flat; the right hand's fingers are laid closed round the weapon's haft and
ride with the hand.

blender --background --python Tools/build_desert_orcs.py -- [--only SK_Orc,SK_OrcAxe,SK_OrcBow] [--review DIR] [--measure]
  -> SourceAssets/Enemies/Desert/SK_Orc*.fbx, orcs.json (slots) and Textures/orc_skin_diffuse.png
"""
from pathlib import Path
import importlib.util
import json
import math
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
def arg(name, default=None): return argv[argv.index(name) + 1] if name in argv else default
REVIEW = arg('--review'); ONLY = (arg('--only') or 'SK_Orc,SK_OrcAxe,SK_OrcBow').split(',')
OUT = ROOT / 'SourceAssets/Enemies/Desert'
_argv = sys.argv; sys.argv = [_argv[0], '--']
def _load(name, file):
    s = importlib.util.spec_from_file_location(name, ROOT / 'Tools' / file); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
P = _load('phleg_creatures', 'build_phleg_creatures.py')
kit = _load('npc_kit', 'build_npc_humans.py')
sys.argv = _argv
from sdf_kit import fbm, smooth  # noqa: E402
V3, lin = P.V3, P.lin
kit.OUT, kit.TEX, kit.REVIEW = OUT, OUT / 'Textures', None
norm = lambda v: np.asarray(v, float) / np.linalg.norm(v)
HEIGHT = 186.

# ------------------------------------------------------------------ pieces of clothing the townspeople's kit has not
kit.PIECES['harness'] = dict(offset=.012, thickness=.005, hides=False)
kit.PIECES['wrap'] = dict(offset=.007, thickness=.005, hides=True)
_edge = kit.Body.edge_margin
def edge_margin(self, i, piece, opts):
    b, c = self.bone[i], self.co[i]
    if piece == 'harness':   # two straps crossed over the breastbone and between the shoulder blades
        if b not in self.TORSO and b not in self.ARMS: return -1.
        lo, hi = self.waist_z - .02, self.neck.z + .02
        if c.z < lo: return c.z - lo
        t = (c.z - lo) / (hi - lo)
        w = opts.get('width', .046) * .5
        # Each runs from one hip (|x| .13) to the other shoulder (|x| .125).
        d = min(abs(c.x - (.13 - .255 * t)), abs(c.x + (.13 - .255 * t)))
        return min(w - d * .82, .2 - abs(c.x))
    if piece == 'wrap':   # cloth wound from the ankle to under the knee
        if b not in self.LEGS and b not in self.FEET: return -1.
        return min(self.knee.z - opts.get('below', .07) - c.z, c.z - (self.ankle.z + opts.get('above', -.005)))
    m = _edge(self, i, piece, opts)
    if opts.get('only') and c.x * opts['only'] * (1. if self.shoulder.x > 0 else -1.) < 0: return -1.   # +1 his left side
    return m
kit.Body.edge_margin = edge_margin
def forearm_u(self, c):
    """0 at the elbow, 1 at the wrist along the forearm itself (the kit's goes by height: its cuffs would sit aslant once the arm is laid on the skeleton's)."""
    d = self.wrist - self.elbow; return ((abs(c.x) - abs(self.elbow.x)) * (abs(self.wrist.x) - abs(self.elbow.x)) + (c.y - self.elbow.y) * d.y + (c.z - self.elbow.z) * d.z) / max(1e-6, d.length_squared)
kit.Body.forearm_u = forearm_u

LEATHER = dict(fabric='brown_leather', tint=[.042, .026, .016], slot='Leather')
IRON = dict(fabric='metal_plate_02', tint=[.14, .135, .13], slot='Iron')
FUR = dict(fabric='wool_boucle', tint=[.075, .05, .032], slot='Fur')
HIDE = dict(fabric='brown_leather', tint=[.12, .078, .045], slot='Hide')
WOOL = dict(fabric='caban', tint=[.05, .038, .027], slot='Wool')
LINEN = dict(fabric='rough_linen', tint=[.15, .115, .075], slot='Linen')
both = lambda name, w: {f'{s}-{name}': w for s in 'lr'}
TARGETS = {
    # An orc's skull: low sloped forehead, a shelf of brow, small deep eyes, a broad flat nose, a great underslung jaw.
    'forehead-trans-backward': .9, 'forehead-scale-vert-decr': .8, 'forehead-temple-decr': .4, 'forehead-nubian-decr': .6,
    'eyebrows-trans-forward': 1., 'eyebrows-trans-down': .55, 'eyebrows-angle-down': .8,
    **both('eye-scale-decr', .3), **both('eye-trans-in', .3), **both('eye-height2-decr', .1), **both('cheek-bones-incr', 1.),
    'nose-scale-horiz-incr': .9, 'nose-flaring-incr': 1., 'nose-width1-incr': .8, 'nose-width2-incr': .9, 'nose-width3-incr': 1., 'nose-point-up': .8, 'nose-scale-depth-decr': .6, 'nose-curve-concave': .4, 'nose-nostrils-width-incr': .8,
    'chin-width-incr': 1., 'chin-prognathism-incr': 1., 'chin-bones-incr': 1., 'chin-height-incr': .45, 'chin-prominent-incr': .4,
    'mouth-scale-horiz-incr': .8, 'mouth-angles-down': .8, 'mouth-lowerlip-volume-incr': .7, 'mouth-lowerlip-middle-up': .5, 'mouth-trans-forward': .3,
    **both('ear-shape-pointed', 1.), **both('ear-scale-incr', .9), **both('ear-wing-incr', .6), **both('ear-rot-backward', .6),
    'neck-scale-horiz-incr': 1., 'neck-scale-depth-incr': .8, 'head-square': .6,
    'torso-vshape-incr': .5, 'torso-muscle-pectoral-incr': .9, 'torso-muscle-dorsi-incr': 1., 'measure-shoulder-dist-incr': .4,
    **both('upperarm-shoulder-muscle-incr', .8), **both('upperarm-muscle-incr', .8), **both('lowerarm-muscle-incr', .9),
    **both('hand-scale-incr', .5), **both('hand-fingers-diameter-incr', .7),
}
MACRO = {'gender': 1., 'age': .62, 'muscle': 1., 'weight': .68, 'height': .7, 'proportions': .55, 'cupsize': .5, 'firmness': .5, 'race': {'african': .4, 'asian': .3, 'caucasian': .3}}
BASE = dict(height_cm=HEIGHT, macro=MACRO, targets=TARGETS, skin='old_caucasian_male', skin_texture='SourceAssets/Enemies/Desert/Textures/orc_skin_diffuse.png', eye_texture='SourceAssets/Enemies/Desert/Textures/orc_eye.png',
            skin_subsurface=[.7, .62, .3], eyes='brownlight', eyebrows='eyebrow009', eyelashes='eyelashes02', hair=None)
BOOTS = dict(piece='boots', height=.13, **LEATHER)
SPECS = {
    'SK_Orc': dict(BASE, outfit=[dict(piece='harness', **LEATHER), dict(piece='furcollar', depth=.13, open=.05, lapel=.35, **FUR), dict(piece='mailskirt', bottom=.36, **HIDE),
                                 dict(piece='belt', width=.085, offset=.034, **LEATHER), dict(piece='cuff', **{'from': .5, 'to': .97}, **LEATHER), dict(piece='wrap', **LINEN), BOOTS]),
    'SK_OrcAxe': dict(BASE, macro=dict(MACRO, weight=.76, age=.7), outfit=[dict(piece='trousers', offset=.017, **WOOL), dict(piece='vest', open=.018, lapel=.3, lapel_from=.2, bottom=.05, armhole=.02, offset=.012, **HIDE),
                                 dict(piece='mailskirt', bottom=.24, **HIDE), dict(piece='belt', width=.09, offset=.034, **LEATHER), dict(piece='pauldron', only=1, drop=.13, inner=.07, offset=.03, **IRON),
                                 dict(piece='vambrace', offset=.012, **IRON), dict(piece='helmet', **IRON), dict(BOOTS, height=.2)]),
}
SPECS['SK_OrcBow'] = SPECS['SK_OrcAxe']


# ------------------------------------------------------------------ textures
def make_textures():
    folder = OUT / 'Textures'; folder.mkdir(parents=True, exist_ok=True)
    def load(p):
        im = bpy.data.images.load(str(p)); w, h = im.size; a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a); return a.reshape(h, w, 4)
    def save(a, p):
        im = bpy.data.images.new(p.stem, a.shape[1], a.shape[0], alpha=True); im.pixels.foreach_set(np.clip(a, 0, 1).astype(np.float32).ravel()); im.filepath_raw = str(p); im.file_format = 'PNG'; im.save()
    def blur(x, r):   # box blur, twice, by running sums
        for _ in range(2):
            for ax in (0, 1):
                n = x.shape[ax]; c = np.cumsum(np.concatenate([np.zeros_like(np.take(x, [0], ax)), x], ax), ax, dtype=np.float64)
                hi = np.minimum(np.arange(n) + r + 1, n); lo = np.maximum(np.arange(n) - r, 0); shape = [1, 1]; shape[ax] = n
                x = ((np.take(c, hi, ax) - np.take(c, lo, ax)) / (hi - lo).reshape(shape)).astype(np.float32)
        return x
    src = load(next((kit.DATA / 'skins/old_caucasian_male').glob('*diffuse*.png')))
    h, w = src.shape[:2]; rgb = src[..., :3]; lum = rgb @ np.array([.3, .59, .11], np.float32)
    red = np.clip((rgb[..., 0] - rgb[..., 1]) - blur(rgb[..., 0] - rgb[..., 1], w // 24), -.2, .2)   # lips, knuckles, nose: warmer than round them
    fine = lum / np.maximum(blur(lum, w // 90), .05)                                                 # the old man's creases and pores
    broad = np.clip(lum / max(float(np.median(lum[lum > .1])), .1), .5, 1.25)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32); Q = np.stack([x, y, np.zeros_like(x)], -1).reshape(-1, 3) * (2048. / w)
    def fb(size, octs, seed): return np.concatenate([fbm(q / size, octs, seed) for q in np.array_split(Q, 32)]).reshape(h, w).astype(np.float32)
    m1 = fb(190., 3, 3); m2 = fb(46., 3, 7); m3 = fb(9., 2, 11)
    base = np.array([112., 112., 86.], np.float32) / 255.; dark = np.array([70., 74., 56.], np.float32) / 255.; pale = np.array([148., 140., 110.], np.float32) / 255.; warm = np.array([112., 84., 66.], np.float32) / 255.
    mix = lambda a, b, t: a + (b - a) * np.clip(t, 0, 1)[..., None]
    c = mix(np.broadcast_to(base, rgb.shape), dark, .55 * smooth(-.05, .5, m1) + .3 * smooth(.1, .55, m2)); c = mix(c, pale, .5 * smooth(.0, .5, -m1)); c = mix(c, dark, .5 * smooth(.42, .6, m3) * smooth(-.1, .3, m2))   # blotches, then freckles in them
    c = mix(c, warm, np.clip(red * 7., 0, .75))
    c = c * np.clip(fine, .45, 1.25)[..., None] ** 1.5 * (broad ** .7)[..., None]
    out = np.ones((h, w, 4), np.float32); out[..., :3] = c; save(out, folder / 'orc_skin_diffuse.png')
    # The eyes: a yellowed white, the iris amber.
    e = load(kit.DATA / 'eyes/materials/brownlight_eye.png'); col = e[..., :3]; sat = col.max(-1) - col.min(-1); white = np.clip((col.min(-1) - .45) / .3, 0, 1)[..., None]
    amber = col * np.array([1.7, 1.05, .3], np.float32); e[..., :3] = col * white * np.array([.78, .68, .46], np.float32) + amber * (1 - white); save(e, folder / 'orc_eye.png')


# ------------------------------------------------------------------ from the human rig to the skeleton's
FINGERS = ('thumb', 'index', 'middle', 'ring', 'pinky')
def rot_between(a, b):
    a, b = norm(a), norm(b); v = np.cross(a, b); c = float(a @ b); K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + K + K @ K / (1. + c)
def rot_axis(ax, ang):
    ax = norm(ax); K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]]); return np.eye(3) + math.sin(ang) * K + (1 - math.cos(ang)) * K @ K
def basis(z, s):
    z = norm(z); y = norm(s - z * (s @ z)); return np.stack([np.cross(y, z), y, z], 1)

def haft():
    """The weapon in the right fist: a point in the grip and the direction of its head (as the first orc held its club), and
    the way a blow falls (along the hand)."""
    g = P.along('hand_r', .6); h = P.dirn('hand_r'); d = norm(np.cross(h, V3(0, 0, 1)) * -1 + V3(0, 0, -.25)); e = norm(h - d * (h @ d)); return g, d, e

class Conform:
    def __init__(self, Js, Jd, fist):
        self.Js, self.Jd = Js, Jd; self.T = {}
        Hs, Ts = (lambda b: Js[b][0]), (lambda b: Js[b][1]); Hd, Td = (lambda b: Jd[b][0]), (lambda b: Jd[b][1])
        trunk = ['pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01', 'head']
        for b, n in zip(trunk, trunk[1:] + [None]):
            k = 1. if n is None else float(np.clip((Hd(n) - Hd(b))[2] / (Hs(n) - Hs(b))[2], .6, 1.6))
            gx, gy = {'spine_02': (1.06, 1.08), 'spine_03': (1.12, 1.16), 'neck_01': (1.12, 1.16), 'head': (1.05, 1.05)}.get(b, (1.04, 1.04)); self.T[b] = (np.diag([gx, gy, k * (1.04 if n is None else 1.)]), Hs(b), Hd(b))
        def limb(b, n, R0=np.eye(3), girth=1.):
            ds, dd = Hs(n) - Hs(b), Hd(n) - Hd(b); R = rot_between(R0 @ norm(ds), dd) @ R0; k = np.linalg.norm(dd) / np.linalg.norm(ds); a = norm(ds)
            self.T[b] = (R @ (np.eye(3) * girth + (k - girth) * np.outer(a, a)), Hs(b), Hd(b)); return R
        self.twist = {}
        for S in 'lr':
            limb(f'clavicle_{S}', f'upperarm_{S}', girth=1.16); R = limb(f'upperarm_{S}', f'lowerarm_{S}', girth=1.24); R = limb(f'lowerarm_{S}', f'hand_{S}', R, 1.18)
            # The hand by its whole frame: along to the middle knuckle, across from the little finger's to the forefinger's.
            hs, hd = Hs(f'middle_01_{S}') - Hs(f'hand_{S}'), Hd(f'middle_01_{S}') - Hd(f'hand_{S}'); cs, cd = Hs(f'index_01_{S}') - Hs(f'pinky_01_{S}'), Hd(f'index_01_{S}') - Hd(f'pinky_01_{S}')
            Rh = basis(hd, cd) @ basis(hs, cs).T; k = np.linalg.norm(hd) / np.linalg.norm(hs); a = norm(hs)
            self.T[f'hand_{S}'] = (Rh @ (np.eye(3) * 1.1 + (k - 1.1) * np.outer(a, a)), Hs(f'hand_{S}'), Hd(f'hand_{S}'))
            ax = norm(Hd(f'hand_{S}') - Hd(f'lowerarm_{S}')); u = R @ cs; v = Rh @ cs; u = norm(u - ax * (u @ ax)); v = norm(v - ax * (v @ ax)); tw = math.atan2(np.cross(u, v) @ ax, u @ v); self.twist[S] = tw
            closed = fist and S == 'r'
            if closed: g, d, e = haft()
            for f in FINGERS:
                seg = [f'{f}_0{j}_{S}' for j in (1, 2, 3)]; at = Hd(seg[0]); Rf = Rh
                if closed:
                    # Curled about the haft: the knuckles bend toward the palm, joint after joint.
                    side = norm(np.cross(hd, d)); palm = side if side @ (g - (Hd(f'hand_{S}') + hd * .5)) >= 0 else -side
                for j, b in enumerate(seg):
                    s1 = Hs(seg[j + 1]) if j < 2 else Ts(b); ds = s1 - Hs(b); L = np.linalg.norm(ds)
                    dd = (Hd(seg[j + 1]) if j < 2 else Td(b)) - Hd(b); L = np.linalg.norm(dd)
                    if closed:
                        if f == 'thumb': dd = norm([norm(hd) * .55 + palm * .75 + d * .35, norm(hd) * .75 + palm * .35 - d * .1, norm(hd) * .5 - palm * .5 - d * .2][j])
                        else:
                            ang = math.radians((62, 150, 215)[j]); dd = norm(hd) * math.cos(ang) + palm * math.sin(ang)
                        dd = dd * L
                    elif f != 'thumb' and j == 0: pass
                    R = rot_between(Rf @ norm(ds), dd) @ Rf; k = L / np.linalg.norm(ds); a = norm(ds)
                    self.T[b] = (R @ (np.eye(3) * 1.12 + (k - 1.12) * np.outer(a, a)), Hs(b), at if closed else Hd(b)); at = at + dd; Rf = R
            R = limb(f'thigh_{S}', f'calf_{S}', girth=1.14); limb(f'calf_{S}', f'foot_{S}', R, 1.14)
            fs, fd = Hs(f'ball_{S}') - Hs(f'foot_{S}'), Hd(f'ball_{S}') - Hd(f'foot_{S}'); yaw = math.atan2(fd[1], fd[0]) - math.atan2(fs[1], fs[0]); R = rot_axis(V3(0, 0, 1), yaw); kz = Hd(f'foot_{S}')[2] / Hs(f'foot_{S}')[2]
            self.T[f'foot_{S}'] = (R @ np.diag([1., 1., kz]), Hs(f'foot_{S}'), Hd(f'foot_{S}'))
            at = Hd(f'foot_{S}') + R @ np.diag([1., 1., kz]) @ fs; self.T[f'ball_{S}'] = (R @ np.diag([1., 1., kz]), Hs(f'ball_{S}'), at)
        self.fist = fist
    def apply(self, V, W):
        """V (N,3) cm; W {bone: (N,)} -> new positions."""
        out = np.zeros_like(V); tot = np.zeros(len(V))
        for b, w in W.items():
            i = np.nonzero(w > 1e-5)[0]
            if not len(i): continue
            if b not in self.T: raise RuntimeError(f'no place for bone {b}')
            M, hs, hd = self.T[b]; X = (V[i] - hs) @ M.T
            if b.startswith('lowerarm'):   # the forearm's twist, spread from the elbow to the wrist
                S = b[-1]; L = self.Jd[f'hand_{S}'][0] - self.Jd[b][0]; ax = norm(L); t = np.clip(X @ ax / np.linalg.norm(L), 0, 1) * self.twist[S]
                c, s = np.cos(t)[:, None], np.sin(t)[:, None]; X = X * c + np.cross(ax, X) * s + ax * (X @ ax)[:, None] * (1 - c)
            out[i] += w[i, None] * (X + hd); tot[i] += w[i]
        return out / np.maximum(tot, 1e-6)[:, None]


# ------------------------------------------------------------------ what is made on the skeleton itself (cm, +X forward)
def tube_mesh(name, pts, radii, sides=12, mat=None, cap=True):
    pts = [np.asarray(p, float) for p in pts]; bm = bmesh.new(); rings = []; up = None
    for i, (p, r) in enumerate(zip(pts, radii)):
        t = norm(pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)])
        if up is None: up = norm(np.cross(t, V3(0, 0, 1) if abs(t[2]) < .9 else V3(0, 1, 0)))
        up = norm(up - t * (up @ t)); o = np.cross(t, up)
        rings.append([bm.verts.new(p + (up * math.cos(2 * math.pi * k / sides) + o * math.sin(2 * math.pi * k / sides)) * r) for k in range(sides)])
    for a, b in zip(rings, rings[1:]):
        for k in range(sides): bm.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    if cap: bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for p in me.polygons: p.use_smooth = True
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); return ob

def finish(ob, slot, bone, tile):
    P.add_material(ob, slot); P.to_metres(ob); kit.box_uv(ob, tile); ob.vertex_groups.new(name=bone).add(list(range(len(ob.data.vertices))), 1., 'REPLACE'); return ob

def slot(slots, d): slots[d['slot']] = {'type': 'fabric', 'fabric': d['fabric'], 'tint': d['tint'], 'tile_cm': kit.TILE_CM[d['fabric']], 'gain': kit.fabric_gain(d['fabric'], kit.CLOTH)}; return kit.TILE_CM[d['fabric']]

def club(slots):
    g, d, e = haft(); s = np.cross(d, e); B = P.Body(tag_reach=.6); q = lambda t, a=0., b=0.: g + d * t + e * a + s * b
    # A great beast's thighbone: the knee's two condyles for a head, the hip's ball and trochanter past the fist, a bowed shaft.
    B.tube('hand_r', P.catmull([q(-11), q(4, .4), q(22, 1.4), q(40, 1.0), q(52)], 24), np.interp(np.linspace(0, 1, 24), [0, .15, .5, .8, 1], [2.5, 2.05, 2.1, 2.9, 4.2]), tag='club', k=.8)
    B.ells('hand_r', [P.ell(q(57, 1.0, 3.9), (4.0, 4.3, 5.4), d), P.ell(q(56.2, 1.0, -3.7), (3.7, 4.0, 5.0), d)], tag='club', k=1.4); B.sub(P.Balls('sub', 1.4, [q(60.5, 3.8, 0)], [2.8]))
    B.balls('hand_r', [q(-15, 2.6, .6)], [3.1], tag='club', k=1.1); B.ells('hand_r', [P.ell(q(-14, -2.2, 0), (2.4, 2.2, 3.4), d)], tag='club', k=1.3)
    B.disp(lambda Q: .05 * fbm(Q / 1.6, 2, 81))
    def look(body, ops, V, N):
        t = (V - g) @ d; grain = fbm(np.stack([(V - g) @ e, (V - g) @ s, t / 9.], 1) / 1.1, 3, 5); mott = fbm(V / 6., 2, 9)
        col = lin(204, 188, 152)[None] * (.86 + .3 * grain + .2 * mott)[:, None]; ends = (smooth(46, 58, t) + smooth(-9, -14, t))[:, None]
        col = col * (1 - .3 * ends) + lin(150, 122, 82)[None] * .3 * ends; crack = smooth(.45, .62, np.abs(grain))[:, None]; col = col * (1 - .55 * crack)
        stain = (smooth(50, 60, t) * smooth(-.1, .3, mott))[:, None]; col = col * (1 - .6 * stain) + lin(74, 30, 20)[None] * .6 * stain
        return col * (.5 + .5 * P.sdf_ao(V, N, ops))[:, None], np.zeros(len(V))
    ob, _ = P.field_object('club', B, .5, .35, look); slots['Bone'] = {'type': 'bone'}; out = [finish(ob, 'Bone', 'hand_r', 100.)]
    tile = slot(slots, LEATHER); n = 40; wrap = tube_mesh('grip', [q(-8 + 17 * i / n, .15) for i in range(n + 1)], [2.55 + .16 * abs(math.sin(math.pi * i * .5)) for i in range(n + 1)], 14); return out + [finish(wrap, 'Leather', 'hand_r', tile)]

def axe(slots):
    g, d, e = haft(); s = np.cross(d, e); out = []; q = lambda t, a=0., b=0.: g + d * t + e * a + s * b
    tw = slot(slots, dict(HIDE, slot='Haft', tint=[.1, .058, .03])); n = 30; r = np.interp(np.linspace(0, 1, n), [0, .05, .2, .5, .8, 1], [1.75, 1.85, 1.55, 1.55, 1.75, 1.8])
    out.append(finish(tube_mesh('haft', [q(-20 + 86 * i / (n - 1), -.9 * math.sin(math.pi * i / (n - 1))) for i in range(n)], r, 12), 'Haft', 'hand_r', tw))
    tl = slot(slots, LEATHER); m = 34; out.append(finish(tube_mesh('grip', [q(-8 + 16 * i / m, -.5) for i in range(m + 1)], [1.85 + .16 * abs(math.sin(math.pi * i * .5)) for i in range(m + 1)], 14), 'Leather', 'hand_r', tl))
    # The head: a hammer poll, a thick eye round the haft, and a bearded blade thinning to a curved, nicked edge.
    ti = slot(slots, IRON); slot(slots, dict(IRON, slot='Edge', tint=[.42, .42, .42])); C = 57.; rng = np.random.default_rng(7); NV, bm = 22, bmesh.new()
    us = [-5.2, -4.6, -2.6, -1.2, 0., 1.4, 3., 5., 8., 11., 13.4, 14.8, 15.6]; nick = np.convolve(rng.uniform(0, 1, NV + 1) ** 5, [.25, 1, .25], 'same') * 1.1
    def prof(u):
        f = max(0., (u - 2.) / 13.6); top = 3.3 + 4.6 * f ** 1.6; bot = -3.3 - 9.8 * f ** 2.2; th = np.interp(u, [-5.2, -4.6, -2.6, 0, 2, 5, 11, 14.2, 15.6], [2.2, 2.4, 2.1, 2.75, 2.0, 1.05, .62, .36, .03]); return bot, top, th
    grid = []
    for u in us:
        bot, top, th = prof(u); f = max(0., (u - 2.) / 13.6); row = []
        for j in range(NV + 1):
            v = j / NV; z = bot + (top - bot) * v; bow = 1. - (2 * v - 1.05) ** 2; uu = u + f ** 2 * (1.9 * bow - 1.4) - (nick[j] if u > 15. else nick[j] * .45 if u > 14.5 else 0.); edge = 1. - .55 * max(0., abs(2 * v - 1) - .8) / .2
            row.append([bm.verts.new(q(C + z, uu, sg * th * edge)) for sg in (1, -1)])
        grid.append(row)
    face = lambda *vs: bm.faces.new(vs); edge_faces = []
    for a in range(len(us) - 1):
        for j in range(NV):
            fs = [face(grid[a][j][0], grid[a + 1][j][0], grid[a + 1][j + 1][0], grid[a][j + 1][0]), face(grid[a][j][1], grid[a][j + 1][1], grid[a + 1][j + 1][1], grid[a + 1][j][1])]
            if us[a] >= 13.: edge_faces += fs
        for j in (0, NV): fs = face(grid[a][j][0], grid[a][j][1], grid[a + 1][j][1], grid[a + 1][j][0])
    for a in (0, len(us) - 1):
        for j in range(NV): face(grid[a][j][0], grid[a][j + 1][0], grid[a][j + 1][1], grid[a][j][1])
    keep = {f for f in edge_faces}; bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for f in bm.faces: f.material_index = 1 if f in keep else 0
    me = bpy.data.meshes.new('axehead'); bm.to_mesh(me); bm.free(); ob = bpy.data.objects.new('axehead', me); bpy.context.scene.collection.objects.link(ob); idx = [p.material_index for p in me.polygons]
    finish(ob, 'Iron', 'hand_r', ti); ob.data.materials.append(bpy.data.materials.get('Edge') or bpy.data.materials.new('Edge'))
    for p, i in zip(me.polygons, idx): p.material_index = i; p.use_smooth = True
    me.set_sharp_from_angle(angle=math.radians(35)); out.append(ob)
    # Rawhide lashed over the head's eye, and an iron cap on the haft's end.
    for t0 in (52., 60.8): out.append(finish(tube_mesh('lash', [q(t0 + .45 * i) for i in range(6)], [2.05, 2.4, 2.25, 2.45, 2.3, 2.05], 14), 'Leather', 'hand_r', tl))
    out.append(finish(tube_mesh('cap', [q(65.2), q(66.2), q(67.6), q(70.5)], [2.0, 2.1, 1.3, .15], 12), 'Iron', 'hand_r', ti)); return out

def dress(name, meshes, slots):
    """Tusks, dreadlocks, claws, studs and spikes, placed on the finished body by touch."""
    skin = next(o for o in meshes if o.data.materials[0].name.startswith('Skin')); out = []
    def tree(o): bm = bmesh.new(); bm.from_mesh(o.data); t = BVHTree.FromBMesh(bm); bm.free(); return t
    body = tree(skin); cast = lambda t, a, b: (lambda h: np.array(h[0]) * 100. if h[0] else None)(t.ray_cast(Vector(np.asarray(a) * .01), Vector(norm(np.asarray(b) - a))))
    V = P.verts_of(skin) * 100.; nose = MARKS['nose']; chin = MARKS['chin']; lip = nose[2] - .3 * (nose[2] - chin[2])
    slots['Bone'] = {'type': 'bone'}
    def bone(ob, c0, c1, b, z0, z1):
        W = P.verts_of(ob); t = np.clip((W[:, 2] - z0) / max(z1 - z0, .1), 0, 1)[:, None]; P.set_colours(ob, c0[None] * (1 - t) + c1[None] * t, np.zeros(len(W))); out.append(finish(ob, 'Bone', b, 100.))
    for sg in (1, -1):
        at = cast(body, V3(60, sg * 2.7, lip - .5), V3(0, sg * 2.7, lip - .5))
        if at is None: raise RuntimeError('no lip')
        pts = P.catmull([at + V3(-1.2, 0, -.8), at + V3(.7, sg * .25, .1), at + V3(1.15, sg * .75, 1.7), at + V3(.75, sg * 1.15, 3.6)], 10); bone(tube_mesh('tusk', pts, .78 * (1 - np.linspace(0, 1, 10) ** 2.2) + .06, 10), lin(150, 118, 70), lin(226, 212, 174), 'head', at[2], at[2] + 2.4)
    groom_kilt(meshes); fur(meshes, out, slots)
    for o in [o for o in meshes if o.name.split('.')[0] == 'trousers']:   # loose heavy wool: folds, deepest behind the knee and over the boot
        P.select_only(o); m = o.modifiers.new('Sub', 'SUBSURF'); m.levels = 1; bpy.ops.object.modifier_apply(modifier=m.name); W = P.verts_of(o) * 100.; k = P.H('calf_l')[2]; z = W[:, 2]
        n = fbm(W / np.array([9., 9., 4.2]), 2, 17) + .6 * fbm(W / np.array([5., 5., 2.4]), 2, 23); amp = .7 + .8 * np.exp(-((z - k) / 9.) ** 2) + .9 * smooth(34, 22, z)
        for v, x in zip(o.data.vertices, n * amp): v.co += v.normal * float(x) * .012
        kit.box_uv(o, kit.TILE_CM['caban'])
    for o in [o for o in meshes if o.name.split('.')[0] == 'wrap']:   # the wrapping's turns
        P.select_only(o); m = o.modifiers.new('Sub', 'SUBSURF'); m.levels = 1; bpy.ops.object.modifier_apply(modifier=m.name)
        for v in o.data.vertices:
            a = math.atan2(v.co.y - math.copysign(.1, v.co.y), v.co.x); f = (v.co.z * 100. / 4.2 + math.copysign(a, v.co.y) / (2 * math.pi)) % 1.; v.co += v.normal * (.0045 * f - .001)
        kit.box_uv(o, kit.TILE_CM['rough_linen'])
    if name == 'SK_Orc':
        # Dreadlocks: rooted over the crown, drawn back into an iron ring and falling between the shoulders.
        slot(slots, dict(FUR, slot='Hair', tint=[.02, .015, .012])); tile = kit.TILE_CM['wool_boucle']; rng = np.random.default_rng(4); hd = P.H('head'); top = V[np.abs(V[:, 1]) < 2][:, 2].max(); knot = V3(hd[0] - 9.5, 0, top - 3.5)
        for i in range(30):
            a = rng.uniform(-1, 1); f = rng.uniform(0, 1); x = hd[0] + 10. - 17. * f; y = a * (5.6 - 1.2 * abs(f - .5)); root = cast(body, V3(x, y, top + 30), V3(x, y, 0))
            if root is None or root[2] < top - 9: continue
            lift = V3(-1.5, a * .4, 1.3); L = rng.uniform(17, 34); end = knot + V3(-4 - rng.uniform(0, 4), a * 7 + rng.uniform(-2, 2), -L); pts = P.catmull([root + V3(.4, 0, -.5), root + lift, knot + V3(0, a * 1.4, rng.uniform(-1, 1.2)), knot + V3(-4.5, a * 3, -L * .3), end], 18)
            pts = pts + .22 * np.stack([np.sin(np.arange(18) * 1.7 + i), np.cos(np.arange(18) * 1.3 + i), np.zeros(18)], 1); r = (.72 + .12 * np.sin(np.arange(18) * 2.4 + i)) * np.interp(np.arange(18), [0, 2, 14, 17], [.7, 1, .9, .35]); out.append(finish(tube_mesh('dread', pts, r, 7), 'Hair', 'head', tile))
        ti = slot(slots, IRON); out.append(finish(tube_mesh('ring', [knot + V3(1.0 - i * .7, 0, .5 - i * .9) for i in range(4)], [2.3, 2.75, 2.75, 2.3], 14), 'Iron', 'head', ti))
        # Teeth and claws on a cord round the neck, resting on the chest.
        for i in range(9):
            a = math.radians(-64 + i * 16); y = 11.5 * math.sin(a); z = P.H('spine_03')[2] + 13.5 - 6.5 * math.cos(a); o = min((h for h in (cast(tree_all(meshes), V3(80, y, z), V3(0, y, z)),) if h is not None), key=lambda h: h[0], default=None)
            if o is None: continue
            L = 3.2 + 1.6 * (i % 2); bone(tube_mesh('fang', P.catmull([o + V3(.5, 0, .4), o + V3(1.0, 0, -L * .5), o + V3(.5, 0, -L)], 6), [.62, .7, .6, .45, .25, .05], 8), lin(120, 92, 56), lin(212, 196, 158), 'spine_03', o[2] - L, o[2])
    else:
        ti = slot(slots, IRON); iron = [o for o in meshes if o.name.split('.')[0] == 'pauldron']; sh = P.H('upperarm_l')
        for up, fwd in ((.95, .0), (.45, .45), (.45, -.45)):
            dr = norm(V3(fwd, 1. - .5 * up, up)); hit = cast(tree(iron[0]), sh + dr * 60, sh)
            if hit is not None: out.append(finish(tube_mesh('spike', [hit - dr * .8, hit + dr * .5, hit + dr * 1.2, hit + dr * 6.5], [1.9, 1.75, 1.35, .08], 10), 'Iron', 'clavicle_l', ti))
        # The skullcap's crest, its cheek guards' rivets.
        cap = tree(next(o for o in meshes if o.name.split('.')[0] == 'helmet')); hd = P.H('head')
        for i in range(5):
            x = hd[0] + 9.5 - i * 4.2; hit = cast(cap, V3(x, 0, 230), V3(x, 0, 0))
            if hit is not None: out.append(finish(tube_mesh('crest', [hit + V3(0, 0, -.6), hit + V3(-.2, 0, .8), hit + V3(-1.4, 0, 3.6 - .4 * abs(i - 1.5))], [1.5, 1.2, .08], 8), 'Iron', 'head', ti))
    return out

def groom_kilt(meshes):
    """The kilt cut into hanging strips of hide, each its own length and torn to a point."""
    for o in [o for o in meshes if o.name.split('.')[0] == 'mailskirt']:
        P.select_only(o); m = o.modifiers.new('Sub', 'SUBSURF'); m.subdivision_type = 'SIMPLE'; m.levels = 2; bpy.ops.object.modifier_apply(modifier=m.name)
        V = P.verts_of(o) * 100.; c = V.mean(0); belt = next(b for b in meshes if b.name.split('.')[0] == 'belt'); bm = bmesh.new(); bm.from_mesh(belt.data); bt = BVHTree.FromBMesh(bm); bm.free(); bz = (P.verts_of(belt) * 100.)[:, 2].mean(); reach = np.full(72, 17.)
        for k in range(72):   # drawn in under the belt at the top, hanging clear below it
            dr = V3(math.cos(k * math.pi / 36), math.sin(k * math.pi / 36), 0); h = bt.ray_cast(Vector((V3(c[0], c[1], bz) + dr * 60) * .01), Vector(-dr))
            if h[0]: reach[k] = np.linalg.norm(np.array(h[0]) * 100. - V3(c[0], c[1], bz))
        t0 = (V[:, 2].max() - V[:, 2]) / (V[:, 2].max() - V[:, 2].min()); q = V - c; rr = np.hypot(q[:, 0], q[:, 1]); lim = np.interp(np.arctan2(q[:, 1], q[:, 0]) % (2 * math.pi), np.arange(73) * math.pi / 36, np.append(reach, reach[0])) - 1.6 + 24. * np.clip(t0 - .2, 0, 1) ** 1.2
        f = np.minimum(1., lim / np.maximum(rr, 1e-3)); V[:, 0] = c[0] + q[:, 0] * f; V[:, 1] = c[1] + q[:, 1] * f; o.data.vertices.foreach_set('co', (V * .01).astype(np.float32).ravel()); o.data.update(); lo, hi = V[:, 2].min(), V[:, 2].max(); rng = np.random.default_rng(12); n = 17; cut = np.sort((np.arange(n) + rng.uniform(-.28, .28, n)) / n); drop = rng.uniform(.0, .42, n); lean = rng.uniform(-.25, .25, n)
        a = ((np.arctan2(V[:, 1] - c[1], V[:, 0] - c[0]) / (2 * math.pi)) - cut[0]) % 1.; e = np.append(cut - cut[0], 1.); i = np.clip(np.searchsorted(e, a, 'right') - 1, 0, n - 1); w = e[i + 1] - e[i]; u = (a - e[i]) / w; r = np.hypot(V[:, 0] - c[0], V[:, 1] - c[1])
        t = (hi - V[:, 2]) / (hi - lo); side = np.minimum(u, 1 - u) * w * 2 * math.pi * r - .35 - 1.1 * np.clip(t - .3, 0, 1)          # cm to the strip's edge
        end = (1. - drop[i] + lean[i] * (u - .5) - .22 * np.abs(u - .5) ** 1.5 + .05 * fbm(V / 2.2, 2, 6) - t) * (hi - lo)
        m_ = np.where(t < .24, end, np.minimum(end, side)); bm = bmesh.new(); bm.from_mesh(o.data); kit.cut_along(bm, [float(x) for x in m_]); bm.to_mesh(o.data); bm.free(); lift = 1.
        for v in o.data.vertices: v.co += v.normal * .003 * math.sin(v.co.z * 40 + 9 * math.atan2(v.co.y, v.co.x))
        kit.box_uv(o, kit.TILE_CM['brown_leather'])

def fur(meshes, out, slots):
    """Locks of fur standing off whatever is made of it, combed down."""
    rng = np.random.default_rng(31)
    for o in [o for o in meshes if o.data.materials[0].name.startswith('Fur')]:
        me = o.data; polys = [p for p in me.polygons if p.area > 1e-7]; A = np.array([p.area for p in polys]); c0 = np.mean([p.center for p in polys], 0); pick = rng.choice(len(polys), 1500, p=A / A.sum()); bm = bmesh.new(); src = []; g = o.vertex_groups
        for k in pick:
            p = polys[k]; vs = [me.vertices[i] for i in p.vertices]; w = rng.dirichlet(np.ones(len(vs))); at = sum((v.co * float(x) for v, x in zip(vs, w)), Vector()); nor = p.normal
            down = Vector((0, 0, -1)); down = (down - nor * down.dot(nor)); down = (down + Vector(rng.normal(0, .3, 3))).normalized(); L = rng.uniform(.03, .062); side = nor.cross(down).normalized() * rng.uniform(.0045, .008)
            a = [at - side - nor * .002, at + side - nor * .002, at + nor * .007]; mid = at + down * L * .5 + nor * .011; b = [mid - side * .7, mid + side * .7, mid + nor * .006]; tip = at + down * L + nor * rng.uniform(.002, .013)
            va = [bm.verts.new(x) for x in a]; vb = [bm.verts.new(x) for x in b]; vt = bm.verts.new(tip)
            for i in range(3): bm.faces.new((va[i], va[(i + 1) % 3], vb[(i + 1) % 3], vb[i])); bm.faces.new((vb[i], vb[(i + 1) % 3], vt))
            src += [p.vertices[int(np.argmax(w))]] * 7
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); n = bpy.data.meshes.new('tufts'); bm.to_mesh(n); bm.free(); t = bpy.data.objects.new('tufts', n); bpy.context.scene.collection.objects.link(t)
        for p in n.polygons: p.use_smooth = True
        P.add_material(t, 'Fur'); kit.box_uv(t, kit.TILE_CM['wool_boucle']); W = {}
        for i, s_ in enumerate(src):
            for e in me.vertices[s_].groups: W.setdefault(g[e.group].name, {})[i] = e.weight
        P.add_weights(t, {b: np.array([d.get(i, 0.) for i in range(len(src))]) for b, d in W.items()}); out.append(t)

def tree_all(meshes):
    bm = bmesh.new()
    for o in meshes: bm.from_mesh(o.data)
    t = BVHTree.FromBMesh(bm); bm.free(); return t


MARKS = {}
def build(name):
    slots = {}
    def extra(info, s, hide): n, c, _ = kit.face_marks(info); MARKS['n'], MARKS['c'] = Vector(n), Vector(c); return []
    result = kit.build(name, SPECS[name], extra); slots = result['slots']
    (OUT / name / f'SK_{name}.fbx').unlink(); (OUT / name).rmdir()          # (the kit's own export: on the human rig, not wanted)
    rig = bpy.data.objects['HumanRig']; meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    for o in list(meshes):
        if o.data.materials and o.data.materials[0].name.split('.')[0] in ('Brow', 'Lash'): meshes.remove(o); bpy.data.objects.remove(o)
    for s in ('Brow', 'Lash'): slots.pop(s, None)
    Js = {b.name: (np.array(b.head_local) * 100., np.array(b.tail_local) * 100.) for b in rig.data.bones}
    P.TSK.clear = lambda: None; keep = set(bpy.context.scene.objects); trig = P.rig_build(); armed = name != 'SK_OrcBow'
    C = Conform(Js, P.J, armed); names = {b.name for b in trig.data.bones}
    print('CHUCK_ORC_TWIST', name, {k: round(math.degrees(v)) for k, v in C.twist.items()}, 'human-only bones', sorted(set(Js) - names))
    for o in meshes:
        V = P.verts_of(o) * 100.; g = {x.index: x.name for x in o.vertex_groups if x.name in Js}; W = {n: np.zeros(len(V)) for n in g.values()}
        for v in o.data.vertices:
            for e in v.groups:
                if e.group in g: W[g[e.group]][v.index] = e.weight
        W = {b: w for b, w in W.items() if w.any()}
        if 'Root' in W: W['pelvis'] = W.get('pelvis', 0) + W.pop('Root')
        if armed:   # the closed fist rides the hand
            pass
        N = C.apply(V, W)
        tot = sum(W.values()); tot[tot < 1e-6] = 1.
        o.data.vertices.foreach_set('co', (N * .01).astype(np.float32).ravel())
        o.vertex_groups.clear(); o.modifiers.clear(); o.parent = None; o.matrix_world.identity()
        D = {}
        for b, w in W.items(): b2 = 'hand_r' if armed and b.split('_0')[0] in FINGERS and b.endswith('_r') else b; D[b2] = D.get(b2, 0) + w / tot
        missing = set(D) - names
        if missing: raise RuntimeError(f'{name}: bones not on the skeleton {missing}')
        P.add_weights(o, D); o.data.update()
        if o.data.materials[0].name.startswith('Skin'): N0, skinV, skinW = V, N, W
    # The face's marks, carried with the head.
    M, hs, hd = C.T['head']
    hsc = rig_scale = None
    for k, m in (('nose', 'n'), ('chin', 'c')): MARKS[k] = None
    hv = np.nonzero(skinW['head'] > .9)[0]; H_ = skinV[hv]; mid = np.abs(H_[:, 1]) < .9; front = H_[mid]
    eyes = P.verts_of(next(o for o in meshes if o.data.materials[0].name.startswith('Eye'))) * 100.; ez = eyes[:, 2].mean()
    c = front[(front[:, 2] < ez - 1.5) & (front[:, 2] > ez - 6.5)]; MARKS['nose'] = c[c[:, 0].argmax()]; c = front[front[:, 0] > MARKS['nose'][0] - 7]; MARKS['chin'] = c[c[:, 2].argmin()]
    print('CHUCK_ORC_FACE', name, 'eyes', eyes.mean(0).round(1), 'nose', MARKS['nose'].round(1), 'chin', MARKS['chin'].round(1), 'sole', round(float(skinV[:, 2].min()), 1), 'top', round(float(skinV[:, 2].max()), 1))
    bpy.data.objects.remove(rig)
    extras = dress(name, meshes, slots) + (club(slots) if name == 'SK_Orc' else axe(slots) if name == 'SK_OrcAxe' else [])
    # One object a slot; the skeleton's rig.
    for o in meshes + extras:
        if not o.data.color_attributes: P.set_colours(o, np.ones((len(o.data.vertices), 3)), np.ones(len(o.data.vertices)))
        while len(o.data.color_attributes) > 1: o.data.color_attributes.remove(next(a for a in o.data.color_attributes if a.name != 'Col'))
        for u in o.data.uv_layers: u.name = 'UVMap'
    ob = P.join(meshes + extras, name); ob.data.update(); lo = P.verts_of(ob)[:, 2].min() * 100
    m = ob.modifiers.new('Armature', 'ARMATURE'); m.object = trig; ob.parent = trig
    used = sorted({ob.data.materials[p.material_index].name.split('.')[0] for p in ob.data.polygons}); slots = {k: v for k, v in slots.items() if k in used}
    print('CHUCK_ORC', name, 'tris', sum(len(p.vertices) - 2 for p in ob.data.polygons), 'low', round(float(lo), 1), 'slots', used)
    if REVIEW: review(ob, name, slots)
    P.select_only(trig, ob); bpy.context.view_layer.objects.active = trig
    bpy.ops.export_scene.fbx(filepath=str(OUT / f'{name}.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, bake_anim=False, **P.TSK.FBX); return slots


def review(ob, name, slots):
    s = bpy.context.scene; s.render.engine = 'BLENDER_EEVEE_NEXT'; s.view_settings.view_transform = 'Standard'
    for m in ob.data.materials:
        k = m.name.split('.')[0]; i = slots.get(k, {}); m.use_nodes = True; nt = m.node_tree; b = nt.nodes.get('Principled BSDF'); b.inputs['Roughness'].default_value = .6
        if 'texture' in i: t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(str(OUT / i['texture'])); nt.links.new(t.outputs[0], b.inputs[0])
        elif i.get('type') == 'bone': t = nt.nodes.new('ShaderNodeVertexColor'); t.layer_name = 'Col'; nt.links.new(t.outputs[0], b.inputs[0])
        else: b.inputs[0].default_value = (*i.get('tint', (.2, .2, .2)), 1); b.inputs['Metallic'].default_value = .8 if k in ('Iron', 'Edge') else 0
    for n, e, r in (('Key', 3.6, (50, 0, 60)), ('Fill', 1.2, (65, 0, -80))): l = bpy.data.lights.new(n, 'SUN'); l.energy = e; o = bpy.data.objects.new(n, l); o.rotation_euler = [math.radians(x) for x in r]; s.collection.objects.link(o)
    s.world = s.world or bpy.data.worlds.new('W'); s.world.use_nodes = True; s.world.node_tree.nodes['Background'].inputs[0].default_value = (.35, .38, .45, 1); s.render.resolution_x, s.render.resolution_y = 700, 900
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); s.collection.objects.link(cam); s.camera = cam; hand = Vector(haft()[0] * .01 + haft()[1] * .1)
    for tag, at, az, el, dist, lens in (('front', (.05, 0, .95), 30, .1, 4.3, 60), ('side', (.05, 0, .95), -80, .1, 4.3, 60), ('back', (0, 0, .95), 205, .15, 4.3, 60), ('face', (.06, 0, 1.63), 28, .05, 1.15, 60), ('hand', hand, -60, .2, 1.5, 60)):
        a = math.radians(az); at = Vector(at); cam.data.lens = lens; cam.location = at + Vector((math.cos(a), math.sin(a), el)).normalized() * dist; cam.rotation_euler = (at - cam.location).to_track_quat('-Z', 'Y').to_euler(); s.render.filepath = str(Path(REVIEW) / f'{name}_{tag}.png'); bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    if '--no-textures' not in argv: make_textures()
    path = OUT / 'orcs.json'; man = json.loads(path.read_text()) if path.exists() else {}
    for n in ONLY: man[n] = {'slots': build(n)}
    path.write_text(json.dumps(man, indent=1) + '\n', encoding='utf-8'); print('CHUCK_ORCS_BUILT', ONLY)
