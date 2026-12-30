"""Blender 4.5.14: the desert's sand skate (Claude, 2026-12-29; docs/regions/SAND-SKATE.md).

A ray that swims through loose sand, the size of a wakeboard to Chuck: a flat kite of a body about a metre long, a raised
pod down its middle that he stands on (smooth between his feet), thorns on its snout and down the root of a tail it holds
up like a sickle, tattered fringes along its leading edges, sand-coloured with brown patches, white beneath. Drawn for
this game after the user's picture of the animal, not copied from it.

The body is one height field over a polar grid (top and belly meeting at the rim), the tail a loft, thorns and fringes
small cones. Its own skeleton: `body`, `head`, three joints out along each wing, six down the tail; weighted by position.
The game poses it in code (SandSkate.cpp) and ripples the wings in its material.

Its frame: centimetres, +X forward, +Y its left, its belly on the ground at z 0.
Colour: vertex RGB the albedo with its occlusion (linear); A gloss (the eyes 1).

blender --background --factory-startup --python Tools/build_sand_skate.py -- [--review DIR]
  -> SourceAssets/Enemies/Desert/Skate/SK_SandSkate.fbx and skate.json
"""
from pathlib import Path
import importlib.util
import json
import math
import sys

import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
REVIEW = argv[argv.index('--review') + 1] if '--review' in argv else None
_spec = importlib.util.spec_from_file_location('phleg_creatures', ROOT / 'Tools/build_phleg_creatures.py')
P = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(P)
import sdf_kit as K  # noqa: E402
from sdf_kit import fbm, smooth  # noqa: E402
lin = P.lin
OUT = ROOT / 'SourceAssets/Enemies/Desert/Skate'

TAIL_X = [-41., -52., -63., -74., -85., -95., -106.]
TAIL_Z = [6.5, 7., 7., 6.6, 6.2, 5.8, 5.5]
WING_Y = [11., 21., 31., 42.]
BONES = {'body': ((-6, 0, 5), (12, 0, 5), None), 'head': ((18, 0, 5), (44, 0, 4), 'body')}
for s, S in ((1, 'l'), (-1, 'r')):
    for i in range(3):
        BONES[f'wing{i + 1}_{S}'] = ((-1, s * WING_Y[i], 3), (-1, s * WING_Y[i + 1], 2), f'wing{i}_{S}' if i else 'body')
for i in range(6):
    BONES[f'tail{i + 1}'] = ((TAIL_X[i], 0, TAIL_Z[i]), (TAIL_X[i + 1], 0, TAIL_Z[i + 1]), f'tail{i}' if i else 'body')

# the outline (left half), from the snout round the wingtip to the root of the tail
RIM = [(50.5, 0), (48.5, 4.5), (43, 10.5), (34, 18.5), (24, 27), (14, 35), (6, 40.5), (0, 43), (-5, 42), (-10, 37), (-17, 29), (-25, 21.5), (-33, 14.5), (-39, 9.5), (-43, 5), (-44, 0)]
CENTRE = np.array([1., 0.])


def catmull(pts, n):
    p = np.array(pts, float); p = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]]); out = []
    for i in range(1, len(p) - 2):
        for t in np.linspace(0, 1, n, endpoint=False):
            a, b, c, d = p[i - 1], p[i], p[i + 1], p[i + 2]
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [p[-2]])


def outline(n):
    half = catmull(RIM, 40); loop = np.vstack([half, (half * [1, -1])[::-1][1:-1]])
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.vstack([loop, loop[:1]]), axis=0), axis=1))]
    at = np.linspace(0, d[-1], n, endpoint=False); L = np.vstack([loop, loop[:1]])
    return np.stack([np.interp(at, d, L[:, 0]), np.interp(at, d, L[:, 1])], 1)


EYES = [np.array([29.5, s * 7.2]) for s in (1, -1)]


def top(x, y, r):
    """The back's height: thin wings, the pod down the middle, brows over the eyes, a ridge."""
    wing = 5.2 * (1 - r ** 2.6) ** .9
    w = np.interp(x, [-44, -34, -20, 10, 26, 40, 50], [4.5, 7., 10.5, 12.5, 11.5, 7.5, 3.])      # the pod's half width
    h = np.interp(x, [-44, -34, -20, 8, 24, 36, 45, 50], [4.4, 6.2, 8.2, 8.6, 7.6, 5.2, 1.8, 0.])   # and height over the wing
    pod = h * np.exp(-(np.abs(y) / w) ** 3.2)
    z = wing + pod
    for e in EYES: z = z + 3.9 * np.exp(-(((x - e[0]) / 4.4) ** 2 + ((y - e[1] + np.sign(e[1]) * .5) / 3.4) ** 2))
    z = z + (.9 * smooth(16, 26, x) + .9 * smooth(-18, -30, x)) * np.exp(-(y / 1.8) ** 2) * (r < .97)       # the thorns' ridge, none where he stands
    for s in (1, -1): z = z - 1.5 * np.exp(-(((x - 23.6) / 2.) ** 2 + ((y - s * 9.2) / 1.5) ** 2))           # the spiracles behind the eyes
    # soft muscle ribs fanned out over the wings
    a = np.arctan2(y, x + 18.); z = z + .28 * np.sin(a * 26.) * smooth(12, 20, np.abs(y)) * smooth(1., .8, r)
    return z


class Mesh:
    def __init__(self): self.V, self.F, self.C, self.A, self.W, self.n = [], [], [], [], [], 0
    def add(self, V, F, C, A, W, solid=False):
        V = np.asarray(V, float)
        if solid:   # (a closed piece: its faces turned outward, whichever way its loops ran)
            c = V - V.mean(0); vol = sum(float(np.dot(c[f[0]], np.cross(c[f[i]], c[f[i + 1]]))) for f in F for i in range(1, len(f) - 1))
            if vol < 0: F = [tuple(f)[::-1] for f in F]
        self.V.append(V); self.F += [tuple(i + self.n for i in f) for f in F]
        self.C.append(np.broadcast_to(C, (len(V), 3)).astype(float)); self.A.append(np.broadcast_to(A, (len(V),)).astype(float))
        self.W.append(W if W is not None else weigh(V)); self.n += len(V)


NAMES = list(BONES)


def weigh(V):
    """Weights by place: out along the wings, down the tail, the snout to the head."""
    W = np.zeros((len(V), len(NAMES))); x, y = V[:, 0], np.abs(V[:, 1]); at = {n: i for i, n in enumerate(NAMES)}
    tail = smooth(-38, -46, x)
    chain = np.stack([smooth(TAIL_X[i] + 5., TAIL_X[i] - 5., x) for i in range(6)], 1); chain[:, 0] = 1.
    t = chain - np.c_[chain[:, 1:], np.zeros(len(V))]
    for i in range(6): W[:, at[f'tail{i + 1}']] = tail * t[:, i]
    j = np.stack([smooth(WING_Y[i] - 5.5, WING_Y[i] + 5.5, y) for i in range(3)], 1); w = j - np.c_[j[:, 1:], np.zeros(len(V))]
    for i in range(3):
        for s, S in ((1, 'l'), (-1, 'r')): W[:, at[f'wing{i + 1}_{S}']] = (1 - tail) * w[:, i] * (V[:, 1] * s > 0)
    rest = (1 - tail) * (1 - j[:, 0]); head = smooth(14, 27, x)
    W[:, at['head']] = rest * head; W[:, at['body']] = rest * (1 - head)
    return W / np.maximum(W.sum(1, keepdims=True), 1e-9)


SAND, PALE, BROWN, DARK, WHITE = lin(196, 158, 108), lin(222, 192, 144), lin(118, 76, 44), lin(66, 42, 28), lin(228, 214, 192)


def hide(V, N=None):
    """The skin's colour: sand, paler toward the rim and over the brows, brown patches with darker rims, freckles."""
    Q = np.c_[V[:, 0], np.abs(V[:, 1]) + 3.1 * np.tanh(V[:, 1] / 2.5), V[:, 2]]
    n = fbm(Q / 16., 3, 11)[:, None]; col = SAND[None] * (1 + .22 * n)
    c = fbm(Q / 6.4 + fbm(Q / 11., 2, 5)[:, None] * .7, 2, 23)
    patch = smooth(.16, .26, c)[:, None]; rim = (smooth(.10, .17, c) * smooth(.30, .22, c))[:, None]
    fade = smooth(43, 30, np.abs(V[:, 1]))[:, None]
    col = col * (1 - .78 * patch * fade) + BROWN[None] * (1 + .3 * n) * (.78 * patch * fade); col = col * (1 - .45 * rim * fade)
    fr = smooth(.38, .5, fbm(Q / 1.9, 2, 31))[:, None]; col = col * (1 - .4 * fr) + DARK[None] * (.4 * fr)
    lt = smooth(.36, .48, fbm(Q / 2.6, 2, 47))[:, None]; col = col * (1 - .4 * lt) + PALE[None] * (.4 * lt)
    return col


def cone(M, base, d, length, r, col, bend=(0, 0, 0), sides=6, segs=4, flat=1., A=.12, tipcol=None, w=None):
    d = np.asarray(d, float); d /= np.linalg.norm(d); b = np.asarray(bend, float)
    u = np.cross(d, [0, 0, 1.] if abs(d[2]) < .9 else [1., 0, 0]); u /= np.linalg.norm(u); v = np.cross(d, u)
    V, F, C = [], [], []
    for i in range(segs + 1):
        t = i / segs; c = np.asarray(base) + d * length * t + b * length * t * t; rr = r * (1 - t) ** .8 + .04
        for k in range(sides): a = 2 * math.pi * k / sides; V.append(c + u * math.cos(a) * rr + v * math.sin(a) * rr * flat); C.append(np.asarray(col) * (1 - t) + np.asarray(tipcol if tipcol is not None else col) * t)
    for i in range(segs):
        for k in range(sides): k1 = (k + 1) % sides; F.append((i * sides + k, i * sides + k1, (i + 1) * sides + k1, (i + 1) * sides + k))
    V = np.array(V); W = np.repeat(weigh(np.asarray(base, float)[None]), len(V), 0) if w is None else w
    M.add(V, F, np.array(C), A, W, True)


def build():
    M = Mesh(); rng = np.random.default_rng(7); NT, NR = 168, 44
    O = outline(NT); rr = np.r_[0, (np.arange(1, NR + 1) / NR) ** .86]
    # ---- the disc, back and belly
    ang = np.arange(NT); rag = .55 * fbm(np.c_[O / 5., np.zeros(NT)], 2, 3) + .35 * np.sin(ang * 2.1)
    lead = smooth(4, 12, np.abs(O[:, 1])) * smooth(-2, 10, O[:, 0])                       # the leading edges
    out = O - CENTRE; dirs = out / np.linalg.norm(out, axis=1, keepdims=True)
    Vt, Vb = [], []
    for i, r in enumerate(rr):
        p = CENTRE + out * r + dirs * (rag * (.4 + 1.1 * lead))[:, None] * smooth(.86, 1., r)
        z = top(p[:, 0], p[:, 1], np.full(NT, r)); zb = np.full(NT, .1) + 1.0 * smooth(.8, 1., r)
        z = np.maximum(z, zb + .55 * (1 - r) + .22) + (1.0 * lead * smooth(.9, 1., r) * (1 + rag))      # the leading edge turned up a little
        Vt.append(np.c_[p, z]); Vb.append(np.c_[p, zb])
    Vt, Vb = np.array(Vt), np.array(Vb); Vb[-1, :, 2] = Vt[-1, :, 2] - .35
    def fan(A, flip):
        V = np.vstack([A[0, :1], A[1:].reshape(-1, 3)]); F = []
        for k in range(NT):
            k1 = (k + 1) % NT; F.append((0, 1 + k, 1 + k1))
            for i in range(NR - 1): a = 1 + i * NT; F.append((a + k, a + NT + k, a + NT + k1, a + k1))
        return V, [f[::-1] for f in F] if flip else F
    V, F = fan(Vt, False); col = hide(V); R = np.r_[0, np.repeat(rr[1:], NT)]
    edge = smooth(.9, 1., R)[:, None]; col = col * (1 - .6 * edge) + PALE[None] * (.6 * edge)
    # shade gathered beside the pod, under the brows and in the spiracles
    h = 1.6; cv = lambda q: top(q[:, 0], q[:, 1], np.minimum(R, .9))
    avg = sum(cv(V[:, :2] + d) for d in np.array([[h, 0], [-h, 0], [0, h], [0, -h]]) * 1.5) / 4; ao = np.clip(1 - .55 * np.maximum(avg - cv(V[:, :2]), 0), .3, 1)[:, None]
    M.add(V, F, col * ao, .0, None)
    V, F = fan(Vb, True); belly = WHITE[None] * (1 + .12 * fbm(V / 5., 2, 61)[:, None]); lo = smooth(.75, 1., R)[:, None]
    M.add(V, F, belly * (1 - .5 * lo) + SAND[None] * .5 * lo, .0, None)
    # the rim's closing strip
    a, b = Vt[-1], Vb[-1]; V = np.vstack([a, b]); F = [(k, k + NT, (k + 1) % NT + NT, (k + 1) % NT) for k in range(NT)]
    M.add(V, F, PALE * .85, .0, None)
    # ---- the tail: deep at its root, whip-thin at its end, flattened, with a crest
    nx, ns = 58, 18; xs = np.linspace(-20, -108, nx); V, F = [], []     # (its root starts deep in the body and swells out of it)
    for i, x in enumerate(xs):
        t = max(0., (x + 37) / -71); root = smooth(-19, -45, x); hw = np.interp(t, [0, .1, .3, .6, .9, 1], [6.6, 5.4, 3.7, 2.1, .9, .12]); hh = np.interp(t, [0, .1, .3, .6, .9, 1], [4.4, 4.3, 3.7, 2.3, 1.0, .12]); zc = np.interp(x, TAIL_X[::-1], TAIL_Z[::-1]) - 1.1 * smooth(-50, -37, x); hw *= .35 + .65 * root; hh *= .3 + .7 * root
        for k in range(ns):
            q = 2 * math.pi * k / ns; c, s = math.cos(q), math.sin(q); V.append((x, hw * c, zc + hh * s * (1. if s < 0 else 1.05) + (.55 * hh * max(0., s) ** 7)))
    V = np.array(V)
    for i in range(nx - 1):
        for k in range(ns): k1 = (k + 1) % ns; a = i * ns; F.append((a + k, a + k1, a + ns + k1, a + ns + k))
    F.append(tuple((nx - 1) * ns + k for k in range(ns)))
    Vh = V.copy(); Vh[:, 1] *= 2.; col = hide(Vh * [1, 1, 1.6]); under = (smooth(-1., -3.2, V[:, 2] - np.interp(V[:, 0], TAIL_X[::-1], TAIL_Z[::-1])) * smooth(-44, -56, V[:, 0]))[:, None]
    col = col * (1 - .75 * under) + WHITE[None] * .75 * under; dk = smooth(-88, -106, V[:, 0])[:, None]; col = col * (1 - .8 * dk) + DARK[None] * .8 * dk
    M.add(V, F, col, .05, None, True)
    # ---- two small fins at the tail's root and one along it
    def fin(x0, x1, y, zb, hgt, lean, sweep):
        n, m = 9, 5; V, F = [], []
        for side in (1, -1):
            for i in range(n):
                t = i / (n - 1); x = x0 + (x1 - x0) * t; hh = hgt * (math.sin(math.pi * min(1., t * 1.12) ** 1.5) ** .8 if t < .89 else math.sin(math.pi * min(1., .89 * 1.12) ** 1.5) ** .8 * (1 - t) / .11)
                for j in range(m): u = j / (m - 1); V.append((x - sweep * u * u, y + lean * u * hh / max(hgt, .1) + side * .45 * (1 - u) * math.sin(math.pi * t) , zb + hh * u))
        for sd in (0, 1):
            for i in range(n - 1):
                for j in range(m - 1):
                    a = sd * n * m + i * m + j; f = (a, a + m, a + m + 1, a + 1); F.append(f if sd else f[::-1])
        V = np.array(V); u = np.tile(np.arange(m) / (m - 1), 2 * n)[:, None]; M.add(V, F, SAND[None] * (1 - u) * .8 + BROWN[None] * u, .05, None, True)
    fin(-37, -48, 5.2, 7.2, 7.5, 4.2, 5.); fin(-37, -48, -5.2, 7.2, 7.5, -4.2, 5.); fin(-66, -80, 0., 9., 5.5, 0., 6.)
    # ---- thorns: down the snout, and from the tail's root to its end; hooks round the eyes
    horn, tip = lin(186, 150, 106), lin(104, 74, 50); z_at = lambda x, y: float(top(np.array([x]), np.array([y]), np.array([.5]))[0])
    for i, x in enumerate(np.linspace(44, 20.5, 10)): cone(M, (x, 0, z_at(x, 0) - 2.0 + (0 if x < 38 else (x - 38) * .1)), (-.55, 0, 1), 3.6 + 1.2 * math.sin(math.pi * i / 9), .8, horn, (-.35, 0, 0), tipcol=tip)
    for x in np.linspace(-26, -41, 6): cone(M, (x, 0, z_at(x, 0) - .8), (-.7, 0, 1), 3. + (-26 - x) * .1, .8, horn, (-.4, 0, 0), tipcol=tip)
    for x in np.linspace(-46, -100, 17):
        t = (x + 37) / -71; hh = np.interp(t, [0, .1, .3, .6, .9, 1], [4.4, 4.3, 3.7, 2.3, 1.0, .12])
        cone(M, (x, 0, np.interp(x, TAIL_X[::-1], TAIL_Z[::-1]) + hh * 1.3), (-.8, 0, 1), 3.6 * (1 - .6 * t), .75 * (1 - .5 * t), horn, (-.4, 0, 0), tipcol=tip)
    for s in (1, -1):
        for a in (-.8, .1, 1.1):
            c = EYES[0 if s > 0 else 1]; p = c + np.array([4.6 * math.cos(a + 1.2), s * 3.9 * math.sin(a + 1.2)]); cone(M, (p[0], p[1], z_at(*p) - .5), (.2 * math.cos(a + 1.2) - .3, s * .55 * math.sin(a + 1.2), 1), 2.4, .55, horn, (-.5, 0, 0), tipcol=tip)
        for i in range(3): x = 40 - i * 4.4; y = s * (4.2 + i * .9); cone(M, (x, y, z_at(x, y) - .5), (-.8, s * .5, 1), 1.5, .5, horn, (-.4, 0, 0), tipcol=tip)
    # ---- the fringes: tatters along the leading edges, thinning toward the wingtips
    for k in range(NT):
        x, y = O[k]
        if lead[k] < .25: continue
        for q in range(2):
            if rng.random() < .28: continue
            t = rng.random(); p = Vt[-1][k] * (1 - t) + Vt[-1][(k + 1) % NT] * t; d = np.r_[dirs[k] * rng.uniform(.5, 1.1) + [-.35, 0], rng.uniform(.25, 1.)]
            cone(M, p - np.r_[dirs[k] * .8, .3], d, rng.uniform(1.6, 4.6) * (.6 + .4 * lead[k]), rng.uniform(.5, .95), SAND * rng.uniform(.75, 1.05), (-.5, 0, rng.uniform(-.2, .3)), sides=5, segs=3, flat=.35, A=0., tipcol=PALE)
    # ---- the eyes: gold with a dark bar, lidded above
    for s, e in zip((1, -1), EYES):
        c = np.array([e[0] + .9, e[1] + s * 1.3, z_at(*e) - 2.05]); R0, nu, nv = 2.1, 40, 24; V = [c + R0 * np.array([math.sin(math.pi * j / nv) * math.cos(2 * math.pi * i / nu), math.sin(math.pi * j / nv) * math.sin(2 * math.pi * i / nu), math.cos(math.pi * j / nv)]) for j in range(nv + 1) for i in range(nu)]
        V = np.array(V); F = [(j * nu + i, (j + 1) * nu + i, (j + 1) * nu + (i + 1) % nu, j * nu + (i + 1) % nu) for j in range(nv) for i in range(nu)]
        look = np.array([.45, s * .85, .3]); look /= np.linalg.norm(look); d = (V - c) / R0; f = d @ look; bar = np.abs(d[:, 2] - look[2] * f); pupil = (f > .62) * (bar < .2)
        col = lin(206, 150, 44)[None] * (1 - .5 * smooth(.75, .4, f)[:, None]); col = np.where(pupil[:, None], lin(6, 5, 4)[None], col)
        M.add(V, F, col, 1., np.repeat(weigh(c[None]), len(V), 0), True)
        # the lid: a cap of skin over the top and back of it
        L0 = R0 * 1.14; V, F = [], []; nl, ml = 28, 12
        for j in range(ml):
            for i in range(nl): a, b = 2 * math.pi * i / nl, .62 * math.pi / 2 * j / (ml - 1) * (1.25 - .35 * math.cos(2 * math.pi * i / nl - math.atan2(look[1], look[0]))); V.append(c + L0 * np.array([math.sin(b) * math.cos(a), math.sin(b) * math.sin(a), math.cos(b)]) - look * .1)
        for j in range(ml - 1):
            for i in range(nl): F.append((j * nl + i, (j + 1) * nl + i, (j + 1) * nl + (i + 1) % nl, j * nl + (i + 1) % nl))
        V = np.array(V); M.add(V, F, hide(V) * .72, 0., np.repeat(weigh(c[None]), len(V), 0), True)
    return M


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    from mathutils import Vector
    arm = bpy.data.armatures.new('SK_SandSkate_Rig'); rig = bpy.data.objects.new('SK_SandSkate_Rig', arm); bpy.context.scene.collection.objects.link(rig); P.select_only(rig)
    bpy.ops.object.mode_set(mode='EDIT')
    for name, (h, t, _) in BONES.items(): b = arm.edit_bones.new(name); b.head = Vector(h) * .01; b.tail = Vector(t) * .01; b.roll = 0.
    for name, (_, _, par) in BONES.items():
        if par: arm.edit_bones[name].parent = arm.edit_bones[par]
    bpy.ops.object.mode_set(mode='OBJECT')
    M = build(); V, C, A, W = np.vstack(M.V), np.vstack(M.C), np.concatenate(M.A), np.vstack(M.W)
    ob = K.mesh_from('SK_SandSkate', V, M.F); P.set_colours(ob, C, A)
    P.add_weights(ob, {n: W[:, i] for i, n in enumerate(NAMES)})
    P.unwrap(ob); P.add_material(ob, 'Skin')
    stand = float(top(np.array([0.]), np.array([0.]), np.array([0.]))[0]); tris = sum(len(p.vertices) - 2 for p in ob.data.polygons)
    if REVIEW:
        s = bpy.context.scene; s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.light = 'STUDIO'; s.display.shading.color_type = 'VERTEX'; s.display.shading.show_cavity = True; s.display.shading.show_backface_culling = True; s.render.resolution_x, s.render.resolution_y = 900, 640
        cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); s.collection.objects.link(cam); s.camera = cam; cam.data.lens = 50
        for tag, at, to in (('front', (150, 60, 75), (-15, 0, 3)), ('side', (0, 190, 25), (-26, 0, 3)), ('top', (-24, .1, 230), (-24, 0, 0)), ('back', (-190, 60, 75), (-35, 0, 3)), ('face', (82, 28, 34), (28, 2, 6))):
            cam.location = Vector(at); cam.rotation_euler = (Vector(to) - cam.location).to_track_quat('-Z', 'Y').to_euler(); s.render.filepath = str(Path(REVIEW).resolve() / f'skate_{tag}.png'); bpy.ops.render.render(write_still=True)
    P.to_metres(ob); ob.parent = rig; m = ob.modifiers.new('Armature', 'ARMATURE'); m.object = rig
    OUT.mkdir(parents=True, exist_ok=True); P.select_only(rig, ob)
    bpy.ops.export_scene.fbx(filepath=str(OUT / 'SK_SandSkate.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, bake_anim=False, apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False,
                             primary_bone_axis='Y', secondary_bone_axis='X', use_armature_deform_only=False, mesh_smooth_type='FACE', colors_type='LINEAR')
    lo, hi = V.min(0), V.max(0); info = {'stand_z_cm': round(stand, 2), 'tris': tris, 'bounds_cm': [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]], 'bones': {n: {'head': list(h), 'tail': list(t), 'parent': p} for n, (h, t, p) in BONES.items()},
        'note': 'Tools/build_sand_skate.py; the game poses it in code (SandSkate.cpp). stand_z_cm: ASandSkate::StandZ.'}
    (OUT / 'skate.json').write_text(json.dumps(info, indent=1) + '\n', encoding='utf-8'); print('CHUCK_SAND_SKATE_BUILT', tris, info['stand_z_cm'], info['bounds_cm'])


main()
