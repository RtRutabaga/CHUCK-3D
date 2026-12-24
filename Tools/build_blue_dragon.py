"""Blender 4.5.14: the blue dragon of the desert's E6, the frozen world (Claude, 2026-12-24; docs/regions/COLLIDED-DESERT.md, E6).

The 2D game's rule (src/entities/blue_dragon.py): not a boss, but weather with a temper. It sits where it is, cannot be hurt and
does not chase; it only breathes lightning. So it is sculpted in the pose it keeps, crouched on its mound with its wings mantled,
and ADesertDragon (DesertDragon.cpp) moves its bones from there: breathing, neck, head, jaw, frills, wings, tail.

blender --background --factory-startup --python Tools/build_blue_dragon.py [-- --review DIR] [--quick]
  -> SourceAssets/Enemies/BlueDragon/SK_BlueDragon.fbx     skinned, no clips
     .../T_BlueDragon_D.png, _N.png, _ORM.png              baked from the fine mesh (R occlusion, G roughness, B unused)
     .../blue-dragon.json                                  sizes, bones, where the mouth and eyes are
python Tools/build_blue_dragon.py --preview OUT.pkl        the shape's coarse polygons, without Blender

As the beholder (Tools/build_beholder.py, whose bake and skinning helpers this uses): a signed distance field for hide and jaw,
meshed fine (scales and belly plates as a displacement) and coarse; horns, claws, teeth, back spines and the wings' fingers are
swept cones, the membranes sheets between the fingers, all three coloured by vertex. Faces +X, centimetres, Z up, feet at 0.
"""
from pathlib import Path
import importlib.util
import json
import math
import sys
import types

ROOT = Path(__file__).resolve().parents[1]
PREVIEW = sys.argv[sys.argv.index('--preview') + 1] if '--preview' in sys.argv else None
if PREVIEW:
    for m in ('bpy', 'mathutils'): sys.modules[m] = types.ModuleType(m)
    sys.modules['mathutils'].Vector = sys.modules['mathutils'].kdtree = None
import numpy as np
import bpy

_spec = importlib.util.spec_from_file_location('build_beholder', ROOT / 'Tools/build_beholder.py')
bb = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(bb)
kit = bb.kit
smooth, vnoise, fbm, Tube, Balls, Disp, Ellipsoids, Func = (getattr(kit, n) for n in ('smooth', 'vnoise', 'fbm', 'Tube', 'Balls', 'Disp', 'Ellipsoids', 'Func'))
evaluate_binned, catmull, resample, lin, log = kit.evaluate_binned, bb.catmull, bb.resample, bb.lin, kit.log
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
REVIEW = argv[argv.index('--review') + 1] if '--review' in argv else None
QUICK = '--quick' in argv
OUT = ROOT / 'SourceAssets/Enemies/BlueDragon'
HIGH_H, LOW_H, JAW_H = (2.6 if QUICK else 1.5), 4.2, 2.4
TEX = 1024 if QUICK else 4096
rng = np.random.default_rng(20261224)
V3 = lambda *a: np.array(a, float)

# ------------------------------------------------------------------ the frame it hangs on (cm)
TAIL = [(-215, 0, 135, 50), (-310, 35, 88, 38), (-395, 115, 46, 29), (-440, 225, 27, 22), (-415, 340, 18, 15), (-335, 425, 12, 9), (-235, 455, 8, 4)]
NECK = [(112, 0, 214, 62), (190, 0, 258, 50), (232, 0, 330, 42), (226, 0, 412, 39), (258, 0, 474, 39), (300, 0, 492, 38)]
H, PITCH, K = V3(316, 0, 496), math.radians(16), 1.34                                          # (K: how much bigger the head is than it was first drawn)
F, U, S_ = V3(math.cos(PITCH), 0, -math.sin(PITCH)), V3(math.sin(PITCH), 0, math.cos(PITCH)), V3(0, 1, 0)
ROT = np.stack([F, S_, U], 1)
hp = lambda a, b, c: H + (F * a + S_ * b + U * c) * K
HINGE = hp(-16, 0, -14)
MOUTH = hp(96, 0, -13)
EYE = lambda s: hp(25, s * 23.5, 13.)
R_EYE = 8. * K
ARM = lambda s: [V3(58, s * 62, 236), V3(-52, s * 176, 372), V3(62, s * 292, 528)]              # wing: shoulder, elbow, wrist
TIPS = lambda s: [V3(-25, s * 690, 640), V3(-150, s * 640, 418), V3(-228, s * 505, 246), V3(-240, s * 335, 150)]
FLANK = lambda s: V3(-140, s * 60, 206)
FORE = lambda s: [V3(98, s * 74, 178), V3(44, s * 116, 104), V3(112, s * 114, 34), V3(140, s * 114, 15)]
HIND = lambda s: [V3(-138, s * 72, 140), V3(-58, s * 118, 92), V3(-160, s * 122, 48), V3(-98, s * 122, 14)]


def curve(ctrl, step=6.):
    c = catmull(np.array(ctrl, float), 400); p, s = resample(c[:, :3], step)
    ss = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(c[:, :3], axis=0), axis=1))])
    return p, np.interp(s, ss, c[:, 3]), s


NP, NR, NS = curve(NECK); TP, TR, TS = curve(TAIL)
# the whole spine, tail tip to skull: samples, and the bones' weights along it
TORSO = np.array([(-215, 0, 135), (-150, 0, 160), (-50, 0, 170), (50, 0, 190), (112, 0, 214)], float)
SPINE = np.vstack([TP[::-1], resample(catmull(TORSO, 200), 6.)[0][:-1], NP])
SPARC = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(SPINE, axis=0), axis=1))])
_n = lambda p: SPARC[np.argmin(np.linalg.norm(SPINE - p, axis=1))]
NJ = [NP[int(round(i / 5 * (len(NP) - 1)))] for i in range(6)]
TJ = [TP[int(round(i / 7 * (len(TP) - 1)))] for i in range(8)]
CENTRES = [(f'tail_{i}', _n((TJ[i] + TJ[i + 1]) / 2)) for i in range(6, -1, -1)] + [('hips', _n(V3(-150, 0, 160))), ('chest', _n(V3(50, 0, 190)))] \
    + [(f'neck_{i}', _n((NJ[i] + NJ[i + 1]) / 2)) for i in range(5)] + [('head', SPARC[-1])]


# ------------------------------------------------------------------ the field
def ell(c, r, rot=np.eye(3)): return (np.asarray(c, float), np.asarray(r, float), rot)


def tube(kind, k, pts, rad, n=60):
    c = catmull(np.column_stack([np.asarray(pts, float), rad]), n) if len(pts) > 2 else np.column_stack([np.asarray(pts, float), rad])
    return Tube(kind, k, c[:, :3], c[:, 3])


def hell(c, r): return ell(c, np.array(r, float) * K, ROT)
def htube(kind, k, pts, rad, n=60): return tube(kind, k, pts, [r * K for r in rad], n)


def body_ops():
    ops = [Ellipsoids('add', 26., [ell((58, 0, 182), (128, 72, 90))]), Ellipsoids('add', 34., [ell((-55, 0, 160), (130, 64, 68))]),
           Ellipsoids('add', 30., [ell((-150, 0, 152), (92, 68, 68))]), Tube('add', 34., TP, TR), Tube('add', 30., NP, NR)]
    for s in (1, -1):
        ops += [Ellipsoids('add', 18., [ell((92, s * 62, 186), (54, 32, 66)), ell((52, s * 54, 232), (74, 30, 34))]),               # shoulder, the wing's muscle
                Ellipsoids('add', 20., [ell((-122, s * 76, 122), (86, 38, 70))]),                                                   # thigh
                tube('add', 14., FORE(s), [40, 29, 19, 17]), tube('add', 14., HIND(s), [48, 34, 20, 17]),
                tube('add', 12., ARM(s), [30, 19, 13])]
        for paw, n, sp in ((FORE(s)[3], 4, 26), (HIND(s)[3], 4, 28)):
            for i in range(n):
                a = (i - 1.5) * .34; d = V3(math.cos(a), math.sin(a), 0)
                ops.append(tube('add', 6., [paw, paw + d * sp + V3(0, 0, 5), paw + d * sp * 1.9 + V3(0, 0, -6)], [13, 10, 7.5], 24))
    # the head: skull, cheeks, long snout, brows, lips
    ops.append(Ellipsoids('add', 12., [hell(hp(0, 0, 3), (45, 31, 27))])); ops.append(Ellipsoids('add', 12., [hell(hp(60, 0, 2), (62, 20, 15))]))
    ops.append(Ellipsoids('add', 6., [hell(hp(112, 0, 3), (19, 16.5, 13))]))
    for s in (1, -1):
        ops += [Ellipsoids('add', 9., [hell(hp(-10, s * 24, -10), (30, 13, 22))]),
                htube('add', 5., [hp(46, s * 14, 20), hp(24, s * 25, 26), hp(-4, s * 29, 26), hp(-26, s * 25, 22)], [4, 8, 8.5, 6]),
                htube('add', 4., [hp(112, s * 9, 13), hp(76, s * 12, 16), hp(44, s * 14, 19)], [3.5, 4.5, 4]),
                htube('add', 4., [hp(122, s * 9, -8), hp(76, s * 18.5, -9), hp(24, s * 26, -12)], [4, 5, 5]),
                htube('add', 4., [hp(20, s * 30, 0), hp(2, s * 36, -4), hp(-18, s * 35, -4)], [3, 6, 4])]
    ops.append(Ellipsoids('sub', 4., [hell(hp(66, 0, -17), (58, 13.5, 9))]))                                                    # the palate
    for s in (1, -1):
        ops.append(Balls('sub', 2.5, [EYE(s) + S_ * s * 2], [R_EYE + 1.6])); ops.append(htube('add', 1.5, [EYE(s) + F * 15 + S_ * s * 3, EYE(s) - U * 12 + S_ * s * 7, EYE(s) - F * 16 + S_ * s * 5], [1.8, 3, 1.8], 24))
        ops.append(Ellipsoids('sub', 2.5, [hell(hp(123, s * 10, 9), (6, 4, 3.4))]))
    return ops


def jaw_ops():
    ops = [Ellipsoids('add', 0., [hell(hp(48, 0, -29), (66, 15, 6.5))])]
    for s in (1, -1): ops.append(htube('add', 7., [hp(-18, s * 23, -17), hp(20, s * 23, -26), hp(66, s * 16, -28), hp(110, s * 6, -26)], [11, 9.5, 8, 7]))
    ops.append(Ellipsoids('add', 6., [hell(hp(107, 0, -28), (15, 12, 8))]))
    ops.append(htube('add', 3., [hp(8, 0, -23), hp(48, 0, -21), hp(82, 0, -19), hp(98, 0, -18)], [9, 9, 7, 3]))                       # its tongue
    return ops


def spine_near(P):
    """Nearest spine sample's index and distance, for each point."""
    idx = np.empty(len(P), int); dist = np.empty(len(P))
    for a in range(0, len(P), 20000):
        d = ((P[a:a + 20000, None, :] - SPINE[None]) ** 2).sum(2); idx[a:a + 20000] = d.argmin(1); dist[a:a + 20000] = np.sqrt(d.min(1))
    return idx, dist


TAN = np.gradient(SPINE, axis=0); TAN /= np.linalg.norm(TAN, axis=1, keepdims=True)
DOWN = V3(0, 0, -1) - TAN * TAN[:, 2:3] * -1; DOWN /= np.linalg.norm(DOWN, axis=1, keepdims=True)
_f = (SPINE[:, 0] > -200)[:, None]; DOWN = np.where(_f, np.column_stack([TAN[:, 2], 0 * TAN[:, 1], -TAN[:, 0]]), DOWN)   # (body and neck: a quarter turn, so it stays the throat's side where the neck leans back)


def belly(P):
    """How much of a point is belly plate (0..1), and its place along the spine (cm)."""
    i, dist = spine_near(P); q = P - SPINE[i]; along = SPARC[i] + (q * TAN[i]).sum(1)
    r = q - TAN[i] * (q * TAN[i]).sum(1)[:, None]; c = (r * DOWN[i]).sum(1) / np.maximum(1., np.linalg.norm(r, axis=1))
    return smooth(.76, .86, c) * smooth(SPARC[-1] - 8, SPARC[-1] - 40, along) * (np.abs(P[:, 1]) < 66 + 400 * (P[:, 0] < -230)), along


def scales(P, size, seed):
    """Overlapping-scale cells: distance to the cell's border-ish measure (0 at the seams .. 1 mid-scale), and the cell's random."""
    Q = P / size; f = np.floor(Q); t = Q - f; i = f.astype(np.int64); d1 = np.full(len(P), 9.); d2 = d1.copy(); who = np.zeros(len(P))
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            for dz in (-1, 0, 1):
                a, b, c = i[:, 0] + dx, i[:, 1] + dy, i[:, 2] + dz
                h = [kit._hash(a, b, c, seed + k) for k in range(3)]
                d = (dx + .15 + .7 * h[0] - t[:, 0]) ** 2 + (dy + .15 + .7 * h[1] - t[:, 1]) ** 2 + (dz + .15 + .7 * h[2] - t[:, 2]) ** 2
                nearer = d < d1; d2 = np.where(nearer, d1, np.minimum(d2, d)); who = np.where(nearer, h[0], who); d1 = np.minimum(d1, d)
    return smooth(0., .42, np.sqrt(d2) - np.sqrt(d1)), who


def scale_size(P): return np.where(np.linalg.norm(P - H, axis=1) < 125 * K, 1, np.where((P[:, 2] < 70) & (P[:, 0] > -200), 2, 0))


def cell(P):
    k = scale_size(P); out = np.zeros(len(P)); who = np.zeros(len(P))
    for j, size in enumerate((11., 5.2, 7.)):
        m = k == j
        if m.any(): out[m], who[m] = scales(P[m], size, 31 + 5 * j)
    return out, who


def detail(P):
    c, _ = cell(P); b, along = belly(P); k = scale_size(P)
    amp = np.choose(k, (1.5, .75, .9)); w = amp * (c - .6)
    plate = ((along / 17.) % 1.); w = w * (1 - b) + b * (1.7 * (plate ** .6) - 1.1 - 1.4 * smooth(.93, 1., plate))
    for s in (1, -1): w = w * smooth(9, 14, np.linalg.norm(P - EYE(s), axis=1))
    return w + 1.1 * fbm(P / 26., 3, 91)


# ------------------------------------------------------------------ swept horn and bone, and membranes
class Sheet:
    def __init__(self): self.v, self.f, self.c, self.w = [], [], [], []


def sweep(M, pts, rad, side, ratio, col, weight, n=10):
    """A cone along pts; `side` its cross-section's first axis (its half-width there is rad*ratio). weight(t) -> [(bone, w)]."""
    pts = np.asarray(pts, float); T = np.gradient(pts, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); base = len(M.v)
    for i, (p, t, r) in enumerate(zip(pts, T, rad)):
        a = side - t * (side @ t); a /= np.linalg.norm(a); b = np.cross(t, a); q = i / (len(pts) - 1)
        for j in range(n):
            g = 2 * math.pi * j / n; M.v.append(p + a * math.cos(g) * r * ratio + b * math.sin(g) * r); M.c.append(col(q, g)); M.w.append(weight(q))
    for i in range(len(pts) - 1):
        for j in range(n): M.f.append((base + i * n + j, base + i * n + (j + 1) % n, base + (i + 1) * n + (j + 1) % n, base + (i + 1) * n + j))
    M.f.append(tuple(base + (len(pts) - 1) * n + j for j in range(n))); M.f.append(tuple(base + j for j in range(n - 1, -1, -1)))


HORN0, HORN1 = lin(52, 50, 58), lin(176, 164, 140)


def horn_col(q, g): return (HORN0 * (1 - q ** .8) + HORN1 * q ** .8) * (.86 + .2 * math.sin(q * 46.) * (1 - q)) * (.94 + .06 * math.cos(3 * g))


def claw_col(q, g): return HORN0 * (.55 + .5 * q)


def spine_weights(i):
    s = SPARC[i]; c = [x for _, x in CENTRES]; j = int(np.searchsorted(c, s))
    if j <= 0: return [(CENTRES[0][0], 1.)]
    if j >= len(c): return [(CENTRES[-1][0], 1.)]
    t = (s - c[j - 1]) / (c[j] - c[j - 1]); return [(CENTRES[j - 1][0], 1 - t), (CENTRES[j][0], t)]


def horns(ops):
    M = Sheet(); head = lambda q: [('head', 1.)]
    bow = lambda a, b, c, n=14: catmull(np.array([a, b, c], float), n * 2)[::2]
    taper = lambda r, n, p=.85: r * (1 - np.linspace(0, 1, n)) ** p + .35
    def horn(a, b, c, r, ratio=.85, col=horn_col, w=head, side=S_, n=12):
        P = bow(a, b, c); sweep(M, P, taper(r * (K if a[2] > 380 and a[0] > 200 else 1.), len(P)), side, ratio, col, w, n)
    horn(hp(98, 0, 10), hp(108, 0, 44), hp(128, 0, 84), 12., .7)                                                                       # the one on its snout: a blue's
    for s in (1, -1):
        horn(hp(-20, s * 20, 18), hp(-70, s * 34, 46), hp(-132, s * 38, 62), 12.); horn(hp(-30, s * 27, 4), hp(-66, s * 44, 10), hp(-104, s * 50, 24), 7.5)
        horn(hp(4, s * 28, 28), hp(-12, s * 33, 42), hp(-34, s * 34, 52), 5.)
        for i in range(3): horn(hp(6 - 14 * i, s * 27, -28), hp(-2 - 14 * i, s * 32, -37), hp(-15 - 14 * i, s * 34, -45 + i), 4.2 - .5 * i, w=lambda q: [('jaw', 1.)])
        horn(hp(100, s * 6, -32), hp(100, s * 7, -42), hp(92, s * 8, -50), 3.6, w=lambda q: [('jaw', 1.)])
        for x in np.linspace(24, 118, 14):                                                                                              # teeth, over and under
            y = np.interp(x, [24, 76, 122], [24.5, 17., 8.]) * s; L = 9 + 7 * (x > 98) + rng.uniform(0, 4)
            horn(hp(x, y, -9), hp(x + 1, y * 1.03, -9 - L * .55), hp(x - 1.5, y, -9 - L), 2.7 + .8 * (x > 98), .8, lambda q, g: lin(214, 204, 176) * (.45 + .55 * min(1., q * 3)), n=7)
            y2 = np.interp(x, [20, 66, 110], [21., 14.5, 6.]) * s; L = 7 + 6 * (x > 92) + rng.uniform(0, 3)
            if x < 112: horn(hp(x + 3, y2, -22), hp(x + 4, y2 * 1.05, -22 + L * .55), hp(x + 2, y2 * 1.02, -22 + L), 2.4, .8, lambda q, g: lin(214, 204, 176) * (.45 + .55 * min(1., q * 3)), lambda q: [('jaw', 1.)], n=7)
        for paw, sp, bone in ((FORE(s)[3], 26, 'root'), (HIND(s)[3], 28, 'root')):
            for i in range(4):
                a = (i - 1.5) * .34; d = V3(math.cos(a), math.sin(a), 0); p = paw + d * sp * 1.75 + V3(0, 0, -3)
                horn(p, p + d * 15 + V3(0, 0, 4), p + d * 29 + V3(0, 0, -10), 6.4, .75, claw_col, lambda q: [('root', 1.)], np.cross(d, V3(0, 0, 1)))
        horn(ARM(s)[2] + V3(-4, 0, 4), ARM(s)[2] + V3(18, s * 4, 26), ARM(s)[2] + V3(46, s * -4, 30), 7., .8, claw_col, lambda q, s=s: [(f'wing_fore_{"LR"[s < 0]}', 1.)])
    # the crest: blades down its back, tall on neck and shoulders, small to the tail's end
    s0 = 30.
    while s0 < SPARC[-1] - 16:
        i = int(np.searchsorted(SPARC, s0)); u_ = -DOWN[i]; t = TAN[i]; q = SPARC[i] / SPARC[-1]; big = 13 + 32 * math.exp(-((q - .72) / .2) ** 2) + 14 * math.exp(-((q - .95) / .06) ** 2); big *= rng.uniform(.88, 1.1)
        lo, hi = 0., 160.
        for _ in range(18):
            m = (lo + hi) / 2; ins = evaluate_binned(ops, (SPINE[i] + u_ * m)[None], margin=180.)[0] < 0; lo, hi = (m, hi) if ins else (lo, m)
        b = SPINE[i] + u_ * (lo - 5); w = spine_weights(i)
        P = bow(b, b + u_ * big * .55 - t * big * .16, b + u_ * big - t * big * .62); sweep(M, P, taper(big * .34, len(P), .9), S_, .3, horn_col, lambda q_, w=w: w, 8)
        s0 += 13 + big * .42
    # wing fingers
    for s in (1, -1):
        sd = 'LR'[s < 0]; W = ARM(s)[2]
        for k, tip in enumerate(TIPS(s)):
            P = finger(s, k); sweep(M, P, 9.5 * (1 - np.linspace(0, 1, len(P))) ** .8 + 1.6, V3(1, 0, 0), .9, lambda q, g: lin(44, 70, 122) * (1.1 - .45 * q), lambda q, k=k, sd=sd: finger_weight(sd, k, q))
        for k, tip in enumerate(FRILL(s)):
            o = hp(-24, s * 25, -1); P = np.array([o + (tip - o) * q + U * 5 * math.sin(math.pi * q) for q in np.linspace(0, 1, 9)]); sweep(M, P, taper(3.6, 9), V3(1, 0, 0), 1., horn_col, lambda q, sd=sd: [(f'frill_{sd}', 1.)], 7)
    return M


def FRILL(s): return [hp(-24 - 88 * math.cos(math.radians(a)) * k, s * (25 + 46 * k), -1 + 92 * math.sin(math.radians(a)) * k) for a, k in ((58, .8), (32, 1.), (6, 1.02), (-20, .86), (-46, .62))]


def finger(s, k, n=16):
    W, tip = ARM(s)[2], TIPS(s)[k]; mid = (W + tip) / 2 + V3(-14, s * (34 - 10 * k), 40 - 8 * k)
    c = catmull(np.array([W, mid, tip]), 80); i = np.linspace(0, len(c) - 1, n); return np.stack([np.interp(i, np.arange(len(c)), c[:, a]) for a in range(3)], 1)


def finger_weight(sd, k, q):
    a = float(smooth(.35, .65, q)); return [(f'wing_f{k}_{sd}', 1 - a), (f'wing_g{k}_{sd}', a)] if a > 0 else [(f'wing_f{k}_{sd}', 1.)]


def blend(a, b, t):
    d = {}
    for l, k in ((a, 1 - t), (b, t)):
        for n, w in l: d[n] = d.get(n, 0) + w * k
    d = sorted(((n, w) for n, w in d.items() if w > .01), key=lambda x: -x[1])[:4]; t_ = sum(w for _, w in d); return [(n, w / t_) for n, w in d]


def membranes():
    M = Sheet()
    def panel(A, B, wa, wb, sag, scallop, nu=14, dark=1.):
        nv = len(A) - 1; base = len(M.v)
        for j in range(nu + 1):
            u = j / nu
            for i in range(nv + 1):
                v = i / nv * (1 - scallop * math.sin(math.pi * u) ** .8); x = v * nv; a = int(min(nv - 1, x)); t = x - a
                pa = A[a] * (1 - t) + A[a + 1] * t; pb = B[a] * (1 - t) + B[a + 1] * t
                M.v.append(pa * (1 - u) + pb * u + sag * math.sin(math.pi * u) * v ** .7)
                edge = min(1., 6 * min(u, 1 - u)); ray = .5 + .5 * math.sin(v * 30 + 5 * math.sin(u * 6))
                M.c.append((lin(38, 66, 120) * (1 - edge) + (lin(74, 112, 168) * (1 - v) + lin(116, 124, 172) * v) * edge) * (.8 + .2 * ray) * dark)
                M.w.append(blend(wa(v), wb(v), u))
        for j in range(nu):
            for i in range(nv): q = base + j * (nv + 1) + i; M.f.append((q, q + 1, q + nv + 2, q + nv + 1))
    for s in (1, -1):
        sd = 'LR'[s < 0]; W0, W1, W2 = ARM(s); back = V3(-26, 0, -6)
        for k in range(3): panel(finger(s, k), finger(s, k + 1), lambda v, k=k: finger_weight(sd, k, v), lambda v, k=k: finger_weight(sd, k + 1, v), back, .2)
        fl = np.array([W1 + (FLANK(s) - W1) * t + V3(-20, 0, -10) * math.sin(math.pi * t) for t in np.linspace(0, 1, 16)])
        # from the wrist down the arm, then to the flank: the last finger's panel runs to the elbow-flank line
        fl[0] = W2; q = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(fl, axis=0), axis=1))]); fl = np.stack([np.interp(np.linspace(0, q[-1], 16), q, fl[:, a]) for a in range(3)], 1)
        def arm_w(v, sd=sd): return blend([(f'wing_fore_{sd}', 1.)], blend([(f'wing_arm_{sd}', 1.)], [('hips', 1.)], float(smooth(.55, 1., v))), float(smooth(.12, .4, v)))
        panel(finger(s, 3), fl, lambda v: finger_weight(sd, 3, v), arm_w, back, .16)
        L = lambda a, b, n=16: np.array([a + (b - a) * t for t in np.linspace(0, 1, n)])
        panel(L(W1, W2), L(W0 + V3(20, 0, 0), W2), lambda v: blend([(f'wing_arm_{sd}', 1.)], [(f'wing_fore_{sd}', 1.)], float(smooth(0., .4, v))), lambda v: blend([(f'wing_arm_{sd}', 1.)], [(f'wing_fore_{sd}', 1.)], float(smooth(.3, .8, v))), V3(8, 0, 6), 0.)
        o = hp(-24, s * 25, -1); fr = [L(o, t, 9) for t in FRILL(s)]; wf = lambda v, sd=sd: [(f'frill_{sd}', 1.)]
        for k in range(4): panel(fr[k], fr[k + 1], wf, wf, -F * 3, .24, 8, .9)
    return M


# ------------------------------------------------------------------ bones and weights
def bones():
    B = [('root', V3(0, 0, 0), V3(0, 0, 30), None), ('hips', V3(-150, 0, 160), V3(-50, 0, 170), 'root'), ('chest', V3(-20, 0, 175), V3(90, 0, 205), 'hips')]
    for i in range(5): B.append((f'neck_{i}', NJ[i], NJ[i + 1], 'chest' if i == 0 else f'neck_{i - 1}'))
    B += [('head', H, hp(60, 0, 0), 'neck_4'), ('jaw', HINGE, hp(60, 0, -26), 'head')]
    for i in range(7): B.append((f'tail_{i}', TJ[i], TJ[i + 1], 'hips' if i == 0 else f'tail_{i - 1}'))
    for s in (1, -1):
        sd = 'LR'[s < 0]; W = ARM(s); B += [(f'frill_{sd}', hp(-24, s * 25, -1), hp(-60, s * 50, -1), 'head'), (f'eye_{sd}', EYE(s), EYE(s) + S_ * s * 6, 'head'),
                                            (f'wing_arm_{sd}', W[0], W[1], 'chest'), (f'wing_fore_{sd}', W[1], W[2], f'wing_arm_{sd}')]
        for k in range(4): P = finger(s, k); m = P[len(P) // 2]; B += [(f'wing_f{k}_{sd}', P[0], m, f'wing_fore_{sd}'), (f'wing_g{k}_{sd}', m, P[-1], f'wing_f{k}_{sd}')]
    return B


def chain_near(P, pts, rad):
    """Distance outside a limb's surface, and how far along it (0..1)."""
    c = catmull(np.column_stack([np.array(pts), rad]), 60); p, r = c[:, :3], c[:, 3]
    d = np.linalg.norm(P[:, None] - p[None], axis=2); i = (d - r[None]).argmin(1); return (d - r[None])[np.arange(len(P)), i], i / (len(p) - 1)


def body_weights(P):
    idx, dist = spine_near(P); W = {n: np.zeros(len(P)) for n, _ in CENTRES}
    c = np.array([x for _, x in CENTRES]); s = np.clip(SPARC[idx], c[0], c[-1]); j = np.clip(np.searchsorted(c, s), 1, len(c) - 1); t = (s - c[j - 1]) / (c[j] - c[j - 1])
    for k, (n, _) in enumerate(CENTRES): W[n] = np.where(j == k, t, 0) + np.where(j - 1 == k, 1 - t, 0)
    hd = smooth(74 * K, 50 * K, np.linalg.norm((P - hp(30, 0, 0)) / V3(1.6, 1, 1), axis=1)) * (P[:, 0] > 262) * smooth(H[2] - 92, H[2] - 60, P[:, 2])
    for n in W: W[n] *= 1 - hd
    W['head'] += hd; W['root'] = np.zeros(len(P))
    def take(bone, a):
        for n in W: W[n] = W[n] * (1 - a)
        W[bone] = W.get(bone, np.zeros(len(P))) + a
    for s_ in (1, -1):
        same = P[:, 1] * s_ > 20; sd = 'LR'[s_ < 0]
        for leg, rad in ((FORE(s_), [40, 29, 19, 17]), (HIND(s_), [48, 34, 20, 17])):
            d, t = chain_near(P, leg, rad); take('root', smooth(26, 8, d) * smooth(.14, .46, t) * same)
        take('root', smooth(60, 34, P[:, 2]) * same * (P[:, 0] > -190))
        d, t = chain_near(P, ARM(s_), [30, 19, 13]); a = smooth(22, 6, d) * smooth(.08, .3, t) * same; f = smooth(.4, .6, t)
        take(f'wing_arm_{sd}', a); take(f'wing_fore_{sd}', a * f)
    return W


# ------------------------------------------------------------------ colour
def look(V, N, ops, part):
    n = len(V); c, who = cell(V); mott = fbm(V / 40., 4, 21) * .5 + .5
    if part == 'jaw':
        b = smooth(-.1, -.5, N @ U); up = smooth(.25, .6, N @ U) * smooth(16 * K, 11 * K, np.abs(V[:, 1])); along = np.zeros(n)
    else:
        b, along = belly(V); under = smooth(-.35, -.75, N @ U) * (np.linalg.norm(V - hp(60, 0, 0), axis=1) < 72 * K); up = under * smooth(17 * K, 12 * K, np.abs(V[:, 1])) * smooth(-2 * K, -6 * K, (V - H) @ U) * smooth(118 * K, 110 * K, (V - H) @ F)  # the palate only, not the nostrils or the nose
    top = smooth(-.1, .75, N[:, 2]); col = lin(66, 116, 176) * (1 - top[:, None]) + lin(24, 52, 118) * top[:, None]
    col = col * (.72 + .5 * who[:, None]) * (.75 + .5 * mott[:, None])                                                             # each scale its own shade
    col = col * (.34 + .66 * c)[:, None] + lin(150, 190, 220) * (.10 * smooth(.75, 1., c))[:, None]
    plate = (along / 17.) % 1.; pc = lin(168, 166, 156) * (.7 + .35 * plate)[:, None] * (.8 + .3 * mott)[:, None]; pc = pc * (1 - .7 * smooth(.92, 1., plate))[:, None]
    if part == 'jaw': pc = lin(140, 146, 150) * (.55 + .45 * c)[:, None]
    col = col * (1 - b[:, None]) + pc * b[:, None]
    wet = lin(138, 40, 58) * (.7 + .4 * mott)[:, None]; col = col * (1 - up[:, None]) + wet * up[:, None]
    rough = .5 + .16 * (1 - c) + .1 * b; rough = rough * (1 - up) + .2 * up
    ao = bb.sdf_ao(V, N, ops); return np.clip(col, 0, 1), np.stack([ao, np.clip(rough, .05, 1), np.full(n, .25)], 1)


def preview(path):
    """Coarse shaded views from numpy alone (Blender's own python has it): polygons to draw, pickled."""
    import pickle
    B, J = body_ops(), jaw_ops(); parts = []
    for ops, h in ((B, 11.), (J, 5.)):
        V, Q, N = kit.field_mesh('p', ops, h); parts.append((V, [tuple(q) for q in Q], np.full((len(V), 3), .12) + lin(60, 110, 176)))
    for M in (horns(B), membranes()): parts.append((np.array(M.v), M.f, np.clip(np.array(M.c), 0, 1)))
    tiles = []; L = V3(.4, .5, .8); L /= np.linalg.norm(L)
    for k, (eye, at, sc) in enumerate((((900, -520, 330), (0, 0, 260), 1.0), ((0, -1000, 260), (-20, 0, 250), .95), ((1000, 0, 300), (0, 0, 300), .72), ((620, -300, 480), (360, 0, 480), 3.))):
        eye, at = V3(*eye), V3(*at); f = at - eye; f /= np.linalg.norm(f); r = np.cross(f, V3(0, 0, 1)); r /= np.linalg.norm(r); u = np.cross(r, f); T = []
        for V, Fc, C in parts:
            X = np.stack([(V - at) @ r, -(V - at) @ u, (V - at) @ f], 1)
            for q in Fc:
                p = X[list(q)]; n = np.cross(V[q[1]] - V[q[0]], V[q[2]] - V[q[0]]); l = np.linalg.norm(n)
                if l < 1e-6: continue
                n /= l; n = -n if n @ f > 0 else n; T.append((p[:, 2].mean(), p, C[q[0]] ** .4545 * (.45 + .6 * max(0., n @ L))))
        T.sort(key=lambda x: -x[0]); tiles.append([([(float(450 + a * sc * .62), float(300 + b * sc * .62)) for a, b, _ in p], tuple(int(255 * min(1, x)) for x in c)) for _, p, c in T])
    Path(path).write_bytes(pickle.dumps(tiles))


# ------------------------------------------------------------------ build (Blender)
def bake(low, highs):
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 1; b = sc.render.bake
    b.use_selected_to_active = True; b.cage_extrusion = 3.; b.max_ray_distance = 7.5; b.margin = 8; b.use_clear = True
    grain = bpy.data.images.load(str(bb.GRAIN)); grain.colorspace_settings.name = 'Non-Color'; mats = [bb.bake_material(h, grain) for h in highs]
    skin = low.data.materials[0]; skin.use_nodes = True; node = skin.node_tree.nodes.new('ShaderNodeTexImage')
    bpy.ops.object.select_all(action='DESELECT')
    for h in highs: h.select_set(True)
    low.select_set(True); bpy.context.view_layer.objects.active = low
    for name, kind, kw in (('N', 'NORMAL', dict(normal_space='TANGENT')), ('D', 'DIFFUSE', dict(pass_filter={'COLOR'})), ('ORM', 'EMIT', {})):
        img = bpy.data.images.new(f'T_BlueDragon_{name}', TEX, TEX, alpha=False)
        if name != 'D': img.colorspace_settings.name = 'Non-Color'
        node.image = img; skin.node_tree.nodes.active = node
        for m, out, bsdf, emit in mats: m.node_tree.links.new((emit if kind == 'EMIT' else bsdf).outputs[0], out.inputs['Surface'])
        bpy.ops.object.bake(type=kind, use_selected_to_active=True, margin=8, **kw)
        img.filepath_raw = str(OUT / f'T_BlueDragon_{name}.png'); img.file_format = 'PNG'; img.save(); log('bake', name)
    skin.node_tree.nodes.remove(node)


def sheet_object(name, M, mat):
    ob = kit.mesh_from(name, M.v, M.f); a = ob.data.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER'); C = np.clip(np.array(M.c), 0, 1)
    li = np.empty(len(ob.data.loops), int); ob.data.loops.foreach_get('vertex_index', li); a.data.foreach_set('color', np.column_stack([C[li], np.ones(len(li))]).astype(np.float32).ravel())
    ob.data.uv_layers.new(name='UVMap'); ob.data.materials.append(mat)
    for i, w in enumerate(M.w):
        for b, x in w: (ob.vertex_groups.get(b) or ob.vertex_groups.new(name=b)).add([i], float(x), 'ADD')
    return ob


def build():
    bb.clear_scene(); OUT.mkdir(parents=True, exist_ok=True); B, J = body_ops(), jaw_ops(); box = ([-600, -800, -60], [600, 800, 800])
    fine = [Disp(*box, detail)]; mat = {n: bpy.data.materials.new(n) for n in ('Skin', 'Horn', 'Membrane', 'Eye')}; lows, highs = [], []
    for part, ops, h in (('body', B, LOW_H), ('jaw', J, JAW_H)):
        V, Q, _ = kit.field_mesh(part + '_low', ops, h); lo = kit.make_mesh(part + '_low', V, Q); lo.data.materials.append(mat['Skin'])
        bb.add_weights(lo, body_weights(V) if part == 'body' else {'jaw': np.ones(len(V))}); lows.append(lo)
        hops = ops + (fine if part == 'body' else [Disp(*box, lambda P: .6 * (cell(P)[0] - .6) * smooth(-24 * K, -28 * K, (P - H) @ U))])
        V, Q, N = kit.field_mesh(part + '_high', hops, HIGH_H); hi = kit.make_mesh(part + '_high', V, Q); col, aux = look(V, N, hops, part)
        for nm, arr in (('col', col), ('aux', aux)):
            a = hi.data.color_attributes.new(nm, 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.column_stack([arr, np.ones(len(arr))]).astype(np.float32).ravel())
        highs.append(hi); log(part, f'high={len(V)}')
    arm = bpy.data.armatures.new('BlueDragonRig'); rig = bpy.data.objects.new('BlueDragonRig', arm); bpy.context.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode='EDIT')
    for n, h, t, p in bones():
        e = arm.edit_bones.new(n); e.head, e.tail = tuple(map(float, h)), tuple(map(float, t)); e.parent = arm.edit_bones[p] if p else None
    bpy.ops.object.mode_set(mode='OBJECT'); bpy.ops.object.select_all(action='DESELECT')
    for lo in lows: lo.select_set(True)
    bpy.context.view_layer.objects.active = lows[0]; bpy.ops.object.join(); skin = bpy.context.view_layer.objects.active; skin.name = 'BlueDragon'
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.0015, area_weight=0.); bpy.ops.object.mode_set(mode='OBJECT')
    bake(skin, highs)
    for h in highs: bpy.data.objects.remove(h)
    extra = [sheet_object('horns', horns(B), mat['Horn']), sheet_object('membranes', membranes(), mat['Membrane'])]
    for s in (1, -1):
        E = Sheet(); ax = S_ * s * .93 + F * .36; ax /= np.linalg.norm(ax); fr = kit.frame(ax); R, G = 26, 40
        for i in range(R + 1):
            ps = math.radians(150) * i / R
            for j in range(G):
                g = 2 * math.pi * j / G; E.v.append(EYE(s) + fr @ (V3(math.sin(ps) * math.cos(g), math.sin(ps) * math.sin(g), math.cos(ps)) * R_EYE)); d = math.degrees(ps)
                slit = abs((E.v[-1] - EYE(s)) @ F - ax @ F * R_EYE * math.cos(ps)) < 1. and d < 36
                E.c.append(lin(6, 6, 8) if slit or 40 < d < 46 else lin(232, 190, 84) * (1.15 - d / 70) if d < 42 else lin(60, 62, 70)); E.w.append([(f'eye_{"LR"[s < 0]}', 1.)])
        for i in range(R):
            for j in range(G): E.f.append((i * G + j, (i + 1) * G + j, (i + 1) * G + (j + 1) % G, i * G + (j + 1) % G))
        extra.append(sheet_object(f'eye{s}', E, mat['Eye']))
    bpy.ops.object.select_all(action='DESELECT')
    for o in extra: o.select_set(True)
    skin.select_set(True); bpy.context.view_layer.objects.active = skin; bpy.ops.object.join(); skin.parent = rig; skin.modifiers.new('Armature', 'ARMATURE').object = rig
    bare = sum(1 for v in skin.data.vertices if sum(g.weight for g in v.groups) < .98); log('mesh', f'verts={len(skin.data.vertices)} tris={sum(len(p.vertices) - 2 for p in skin.data.polygons)} bones={len(arm.bones)} unweighted={bare}')
    return rig, skin


def review(rig, ob):
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 32; sc.cycles.use_denoising = True; sc.world = bpy.data.worlds.new('W'); sc.world.use_nodes = True
    sc.world.node_tree.nodes['Background'].inputs['Color'].default_value = (.32, .36, .44, 1)
    l = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN')); sc.collection.objects.link(l); l.rotation_euler = (math.radians(48), 0, math.radians(35)); l.data.energy = 3.2; l.data.color = (1, .9, .78)
    for m in ob.data.materials:
        m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); o = nt.nodes.new('ShaderNodeOutputMaterial'); b = nt.nodes.new('ShaderNodeBsdfPrincipled'); nt.links.new(b.outputs[0], o.inputs[0]); b.inputs['Roughness'].default_value = .45
        if m.name == 'Skin':
            for n, sock in (('D', 'Base Color'), ('N', 'Normal')):
                t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images[f'T_BlueDragon_{n}']; src = t.outputs[0]
                if n == 'N': nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(src, nm.inputs['Color']); src = nm.outputs[0]
                nt.links.new(src, b.inputs[sock])
        else: a = nt.nodes.new('ShaderNodeAttribute'); a.attribute_name = 'Col'; nt.links.new(a.outputs['Color'], b.inputs['Base Color'])
    cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_end = 9000; sc.render.resolution_x, sc.render.resolution_y = 1200, 850
    from mathutils import Vector
    for name, loc, at, lens in (('hero', (1150, -620, 190), (0, 0, 290), 32), ('low', (900, 60, 30), (60, 0, 300), 28), ('side', (0, -1400, 260), (-20, 0, 260), 34), ('head', (660, -300, 500), (380, 0, 480), 42), ('back', (-900, 700, 600), (0, 0, 230), 32)):
        cam.location = loc; cam.rotation_euler = (Vector(at) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = lens
        sc.render.filepath = str(Path(REVIEW) / f'BlueDragon_{name}.png'); bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    if PREVIEW: preview(PREVIEW); sys.exit()
    rig, ob = build()
    if REVIEW: review(rig, ob)
    bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.fbx(filepath=str(OUT / 'SK_BlueDragon.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, bake_anim=False, colors_type='LINEAR', **bb.FBX)
    (OUT / 'blue-dragon.json').write_text(json.dumps({'generator': 'Tools/build_blue_dragon.py', 'blender': bpy.app.version_string, 'quick': QUICK, 'mouth': MOUTH.tolist(), 'hinge': HINGE.tolist(), 'eyes': [EYE(1).tolist(), EYE(-1).tolist()],
        'bones': [b.name for b in rig.data.bones], 'texture': TEX, 'grain': 'ambientCG Leather037 (CC0), as the beholder'}, indent=1) + '\n', encoding='utf-8')
    log('done')
