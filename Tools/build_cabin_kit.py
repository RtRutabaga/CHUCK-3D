"""Blender 4.5.14: the cabin forest's kit (Claude, 2026-12-13; docs/regions/CABIN.md).

blender --background --factory-startup --python Tools/build_cabin_kit.py
  -> SourceAssets/Setting/Cabin/Derived/*.fbx and manifest.json

All modelled here, no downloads, after the user's photos of the real place: tall second-growth Douglas firs (bare mossy trunks
with dead snags, drooping boughs high up), young firs feathered to the ground, the giant old fir with a burnt passage through
its foot that Chuck comes out of (and its blocking mesh), huckleberry, salal and rhododendron bushes, sword ferns, stumps, a cut log,
firewood, cones, the mounted goose head (its eyelid apart, so it can wink) and the round saucer in the trees.
Centimetres, Z up, pivots at the foot. Slots: CabinBark, CabinNeedle, CabinLeaves, CabinSurface (vertex alpha the surface
kind of M_CabinSurface: 10 + 17 * kind, vertex colour its tint).
"""
from pathlib import Path
import hashlib
import json
import math
import random

import bmesh
import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'SourceAssets/Setting/Cabin/Derived'
OUT.mkdir(parents=True, exist_ok=True)
REPORT = []
UP = Vector((0, 0, 1))


def lerp(a, b, t): return a + (b - a) * t
def clamp(x, a=0., b=1.): return max(a, min(b, x))
def smooth(a, b, x):
    t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t)
def lumps(x, y, z, s=0.): return (math.sin(x * .031 + s) * math.cos(y * .027 - s) + .6 * math.sin(y * .067 + z * .041 + s * 2) + .4 * math.cos(z * .093 + x * .071 - s)) / 2.
def K(kind): return (10 + 17 * kind) / 255.


class Kit:
    def __init__(self, slots): self.slots = list(slots); self.v = []; self.c = []; self.f = []; self.m = []; self.uv = []; self.n = {}

    def vert(self, p, col=(1, 1, 1, 0), n=None):
        self.v.append(tuple(p)); self.c.append(tuple(col))
        if n is not None: self.n[len(self.v) - 1] = tuple(n)
        return len(self.v) - 1

    def face(self, idx, slot=0, uv=None):
        self.f.append(tuple(idx)); self.m.append(slot); self.uv.append(uv or [(self.v[i][0] / 100., self.v[i][2] / 100.) for i in idx])


def tube(k, path, radii, sides, col, slot=0, lump=0., seed=0., cap=True, vscale=100., around=1.):
    """A round limb; U once round it (times around), V along it in metres."""
    rows = []; xp = None; ln = 0.; vs = []
    for i, p in enumerate(path):
        d = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        if xp is None: x = d.cross(UP if abs(d.z) < .95 else Vector((1, 0, 0))).normalized()
        else: x = (xp - d * xp.dot(d)).normalized()
        y = d.cross(x).normalized(); xp = x; row = []; t = i / (len(path) - 1)
        if i: ln += (p - path[i - 1]).length
        vs.append(ln / vscale)
        for s in range(sides):
            a = 2 * math.pi * s / sides; n = x * math.cos(a) + y * math.sin(a); r = radii[i] * (1 + lump * lumps(p.x + n.x * 90, p.y + n.y * 90, p.z + a * 40, seed))
            row.append(k.vert(p + n * r, col(p + n * r, t, a)))
        rows.append(row)
    for r in range(len(rows) - 1):
        for s in range(sides):
            j = (s + 1) % sides
            k.face((rows[r][s], rows[r][j], rows[r + 1][j], rows[r + 1][s]), slot, [(s / sides * around, vs[r]), ((s + 1) / sides * around, vs[r]), ((s + 1) / sides * around, vs[r + 1]), (s / sides * around, vs[r + 1])])
    if cap: k.face(tuple(reversed(rows[-1])), slot)
    return rows


def card(k, base, along, side, length, width, slot, cell, shade, droop=.0, segs=3, fold=0., round_up=None, seed=0.):
    """A leaf card: a strip (folded down its middle when fold) from base along its length, drooping; cell (u0, v0, u1, v1), V up the leaf.
    Its normals lean toward round_up (a bush's or bough's own outward), so a crown shades as one mass."""
    d = along.normalized(); s = side.normalized(); up = s.cross(d).normalized(); u0, v0, u1, v1 = cell; rows = []
    if up.z < 0: up = -up
    for r in range(segs + 1):
        t = r / segs; c = base + d * (length * t) - UP * (droop * length * t * t); row = []
        for j, w in enumerate((-.5, 0., .5) if fold else (-.5, .5)):
            n = (up * .55 + (round_up or UP) * .9).normalized()
            row.append((k.vert(c + s * (w * width) - up * (abs(w) * fold * width), (shade, seed, t, 1.), n), (lerp(u0, u1, w + .5), lerp(v0, v1, t))))
        rows.append(row)
    for r in range(segs):
        for j in range(len(rows[0]) - 1):
            q = (rows[r][j], rows[r][j + 1], rows[r + 1][j + 1], rows[r + 1][j]); k.face([a[0] for a in q], slot, [a[1] for a in q])


FULL = (0., 0., 1., 1.)
# (the atlas: image rows run down, V runs up)
FIR, HEM, PINE, MOSS = (0., .5, .5, 1.), (.5, .5, 1., 1.), (0., 0., .5, .5), (.5, 0., 1., .5)
HUCKLE, SALAL, RHODO, SWORD = (0., .5, .5, 1.), (.5, .5, 1., 1.), (0., 0., .5, .5), (.5, 0., 1., .5)


def bark_col(h, seed, moss=1.):
    def f(p, t, a):
        # R: moss (thick at the foot and up its north side: a very mossy wood); G: a shade
        m = clamp((.95 + .25 * math.cos(a - seed)) * (1.15 - p.z / (h * .8)) + .3 * lumps(p.x * 3, p.y * 3, p.z * .8, seed) + .45 * smooth(170, 0, p.z)) * moss
        return (m, .5 + .25 * lumps(p.x * 2, p.y * 2, p.z, seed + 2), 0., 1.)
    return f


def beard(k, rng, q, side, size):
    """Beard moss hanging from a limb at q, spread along side."""
    card(k, q + UP * 2, Vector((rng.uniform(-.12, .12), rng.uniform(-.12, .12), -1)), side, size, size * rng.uniform(.6, .95), 1, MOSS, rng.uniform(.75, 1.15), 0., 2, .1, UP, rng.random())


def bough(k, rng, p, a, ln, rise, shade, r0, cell=FIR, fall=.42, hang=(-.38, -.1), size=1., mossy=0.):
    """A main bough, rising a little then drooping, its sprays along both sides and its tip, moss hanging from it."""
    d = Vector((math.cos(a), math.sin(a), 0)); side = Vector((-d.y, d.x, 0)); pts = []; at = lambda t: p + d * (ln * t) + UP * (rise * ln * t - fall * ln * t * t)
    for i in range(5): pts.append(at(i / 4))
    tube(k, pts, [r0 * (1 - .8 * i / 4) for i in range(5)], 4, lambda q, t, a_: (.35 + .6 * mossy, .45, 0, 1), 0, cap=False)
    n = max(2, int(ln / 62))
    for i in range(n):
        t = .28 + .66 * i / max(1, n - 1); q = at(t)
        for s in (-1, 1):
            sz = (112 + .28 * ln) * (1.05 - .42 * t) * rng.uniform(.8, 1.15) * size
            al = (d * rng.uniform(.45, .8) + side * s * .85 + UP * rng.uniform(*hang))
            card(k, q, al, al.cross(UP).normalized() + UP * rng.uniform(-.25, .25), sz, sz * (.95 if cell == PINE else .74), 1, cell, shade * rng.uniform(.8, 1.15), rng.uniform(.18, .4) if cell != PINE else .06, 2, .12, (UP + d * .5).normalized(), rng.random())
    al = (pts[-1] - pts[-2]).normalized(); card(k, pts[-2], al, side, ln * .25 + 110 * size, 105 * size, 1, cell, shade * 1.15, .25 if cell != PINE else -.1, 2, .12, (UP + d * .5).normalized(), rng.random())
    if rng.random() < mossy:
        for t in (rng.uniform(.15, .35), rng.uniform(.4, .65)): beard(k, rng, at(t), d + side * rng.uniform(-.5, .5), rng.uniform(45, 105))


def trunk(k, rng, seed, h, r, snags, first, moss=1.):
    lean = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), 0)) * h * .012; path = []; radii = []; n = 16
    for i in range(n + 1):
        t = (i / n) ** 1.25; path.append(lean * (t * t) + UP * (h * t) + Vector((math.sin(t * 5 + seed) * 5, math.cos(t * 4 + seed) * 5, 0)) * t); radii.append(r * (1 - .9 * t) * (1 + .38 * math.exp(-t * h / 38.)))
    path[0] -= UP * 25; tube(k, path, radii, 12, bark_col(h, seed, moss), 0, .05, seed, around=round(2 * math.pi * r / 100, 0) or 1.)
    at = lambda z: lean * ((z / h) ** 2) + UP * z
    for i in range(snags):   # bare broken lower limbs, bearded with moss
        z = h * rng.uniform(.1, first + .06); a = rng.uniform(0, 6.283); ln = rng.uniform(35, 190) * (.5 + z / h); d = Vector((math.cos(a), math.sin(a), rng.uniform(-.35, .12))); q = at(z)
        tube(k, [q, q + d * ln * .5 - UP * 3, q + d * ln - UP * ln * .16], [2.6, 1.7, .5], 4, lambda p, t, a_: (.95, .5, 0, 1), 0, cap=False)
        if ln > 60 and i % 3: beard(k, rng, q + d * ln * rng.uniform(.35, .7) - UP * 3, d, rng.uniform(35, 80))
    return at


def fir(k, seed, h, r, first, spread, snags=16):
    """A tall Douglas fir: trunk, dead snags below, boughs from first (a fraction of its height) up."""
    rng = random.Random(seed); at = trunk(k, rng, seed, h, r, snags, first); z = h * first; a = rng.uniform(0, 6)
    while z < h * .985:
        t = (z / h - first) / (1 - first); ln = spread * (1 - t) ** .8 * (.55 + .45 * smooth(0, .22, t)) + 38
        bough(k, rng, at(z), a + rng.uniform(-.35, .35), ln * rng.uniform(.75, 1.15), rng.uniform(.0, .22) + .25 * t, .72 + .42 * t, 4.5 * (1 - .7 * t), mossy=.75 * (1 - t) ** 2 if snags else 0.); a += 2.399; z += lerp(40, 22, t) * rng.uniform(.8, 1.25) * h / 2600. ** 1. if h > 1200 else 15 * rng.uniform(.8, 1.2)
    for i in range(4): card(k, at(h * .965), Vector((math.cos(i * 1.57) * .25, math.sin(i * 1.57) * .25, 1)), Vector((math.cos(i * 1.57 + 1.57), math.sin(i * 1.57 + 1.57), 0)), 120 * min(1, h / 1500) + 25, 70 * min(1, h / 1500) + 15, 1, FIR, 1.2, 0., 2)


def hemlock(k, seed, h, r, first, spread, snags=12):
    """A western hemlock: slim, feathery well down its trunk, its limbs sweeping out and drooping, its very top nodding over."""
    rng = random.Random(seed); at = trunk(k, rng, seed, h, r, snags, first, 1.1); z = h * first; a = rng.uniform(0, 6); big = h > 1200
    while z < h * .97:
        t = (z / h - first) / (1 - first); ln = spread * (1 - t) ** .72 * (.6 + .4 * smooth(0, .15, t)) + 30
        bough(k, rng, at(z), a + rng.uniform(-.4, .4), ln * rng.uniform(.7, 1.15), rng.uniform(.02, .2), .8 + .4 * t, 3.4 * (1 - .7 * t), HEM, .62, (-.6, -.25), 1. if big else .62, mossy=.8 * (1 - t) ** 2 if snags else 0.)
        a += 2.399; z += lerp(42, 24, t) * rng.uniform(.8, 1.25) * h / 2600. if big else 14 * rng.uniform(.8, 1.2)
    top = at(h * .95); nod = Vector((math.cos(seed), math.sin(seed), 0)); s = 1. if big else .45
    for i in range(4): e = i * 1.57; card(k, top, nod * .55 + UP * 1. + Vector((math.cos(e), math.sin(e), 0)) * .22, Vector((math.cos(e + 1.57), math.sin(e + 1.57), 0)), 170 * s, 70 * s, 1, HEM, 1.25, .75, 4)


def whitepine(k, seed, h, r, first, spread, snags=8):
    """A western white pine: a straight mast, one ring of limbs a year, level then turned up at their ends, in long soft tufts."""
    rng = random.Random(seed); at = trunk(k, rng, seed, h, r, snags, first, .85); z = h * first; big = h > 1200
    while z < h * .975:
        t = (z / h - first) / (1 - first); ln = spread * (1 - t) ** .6 * (.65 + .35 * smooth(0, .2, t)) + 34; a0 = rng.uniform(0, 6.28); n = 5 if t < .8 else 4
        for i in range(n): bough(k, rng, at(z + rng.uniform(-8, 8)), a0 + i * 6.283 / n + rng.uniform(-.2, .2), ln * rng.uniform(.7, 1.2), rng.uniform(-.08, .08) + .3 * t, .85 + .35 * t, 4. * (1 - .7 * t), PINE, -.2, (.02, .4), .78 if big else .5, mossy=.5 * (1 - t) ** 2 if snags else 0.)
        z += (lerp(118, 62, t) if big else lerp(58, 36, t)) * rng.uniform(.85, 1.15)
    s = 1. if big else .5
    for i in range(4): e = i * 1.57; card(k, at(h * .955), Vector((math.cos(e) * .2, math.sin(e) * .2, 1)), Vector((math.cos(e + 1.57), math.sin(e + 1.57), 0)), 120 * s, 100 * s, 1, PINE, 1.2, 0., 2)


def windfall(k, seed, ln, r):
    """A fallen trunk long under the moss: its length half sunk, green over all its top, beard hanging from its broken limbs."""
    rng = random.Random(seed); n = 10; path = [Vector((ln * (i / n - .5), math.sin(i * .9 + seed) * 5, r * .55 + math.sin(i * .6 + seed) * 4)) for i in range(n + 1)]
    tube(k, path, [r * (1.12 - .3 * i / n) * (1 + .05 * math.sin(i * 2.3)) for i in range(n + 1)], 14, lambda p, t, a: (clamp(.55 + .02 * (p.z - r * .4) + .25 * lumps(p.x * 4, p.y * 4, p.z * 4, seed)), .5, 0, 1), 0, .1, seed, cap=False, around=3)
    wood_end(k, path[-1], Vector((1, 0, 0)), r * .8, 14, 0., (.2, .13, .07)); wood_end(k, path[0], Vector((-1, 0, 0)), r * 1.1, 14, 0., (.2, .13, .07))
    for i in range(6):
        q = path[2 + i]; s = rng.choice((-1, 1)); d = Vector((rng.uniform(-.4, .4), s, rng.uniform(.3, 1.2))).normalized(); e = q + d * (r + rng.uniform(15, 60)); tube(k, [q + d * r * .7, q.lerp(e, .8), e], [3.5, 2.5, 1.2], 5, lambda p, t, a: (.9, .5, 0, 1), 0, cap=False)
        if e.z > r + 25: beard(k, rng, q.lerp(e, .85), Vector((1, 0, 0)), min(e.z - 4, rng.uniform(28, 55)))


def oldstump(k, seed, r, h):
    """An old felled giant's stump, rotted and mossed over, its top broken in (huckleberry is planted on it)."""
    rng = random.Random(seed); zs = [-20, 0, 18, 45, h * .6, h * .85, h, h * .93]; sides = 22; rows = []
    for i, z in enumerate(zs):
        row = []
        for s in range(sides):
            a = 2 * math.pi * s / sides; rr = r * (1 + .55 * math.exp(-max(z, 0) / 26.) * (1 + .4 * math.cos(a * 5 + seed)) + .05 * math.sin(a * 9 + z * .05)) * (.7 if i == len(zs) - 1 else 1.); zz = z + (h * .13 * math.sin(a * 3 + seed) + h * .07 * math.sin(a * 7)) * smooth(h * .5, h, z)
            row.append(k.vert((math.cos(a) * rr, math.sin(a) * rr, zz), (clamp(.6 + .4 * lumps(math.cos(a) * 90, math.sin(a) * 90, z * 2, seed) + .4 * smooth(h * .7, h, z)), .45, 0, 1)))
        rows.append(row)
    for i in range(len(zs) - 1):
        for s in range(sides): j = (s + 1) % sides; k.face((rows[i][s], rows[i][j], rows[i + 1][j], rows[i + 1][s]), 0, [(s / sides * 4, zs[i] / 100), ((s + 1) / sides * 4, zs[i] / 100), ((s + 1) / sides * 4, zs[i + 1] / 100), (s / sides * 4, zs[i + 1] / 100)])
    mid = k.vert((0, 0, h * .82), (1, .5, 0, 1))
    for s in range(sides): k.face((rows[-1][s], rows[-1][(s + 1) % sides], mid), 0, [(0, 0), (.3, 0), (.15, .4)])


HOLLOW_H = 150.


def giant(k, solid, stub=0.):
    """The old fir he comes out of: 1.5 m through at the waist, its foot flared, a fire-burnt passage clean through it along Y
    (about 92 wide, 150 high, pointed at its top), and its crown far up. The same tree stands in the city's torn end, so he walks
    in there and out here (CitySetting's tear). solid: the same without boughs, for blocking."""
    h = 3800.; sides = 48; rows = []; zs = [-30, 0, 15, 35, 60, 85, 110, 132, 150, 175, 210, 260, 340, 480, 700, 1000, 1400, 1900, 2500, 3100, 3700]
    R = lambda z, a: (78 * (1 - .9 * max(z, 0) / h) * (1 + .62 * math.exp(-max(z, 0) / 55.) * (1 + .33 * math.cos(a * 5 + 1.1)) + .04 * math.sin(a * 11 + z * .013)))
    mouth = lambda z: 46 * math.sqrt(clamp(1 - (max(z, 0) / HOLLOW_H) ** 1.7)) if z < HOLLOW_H else 0.
    col = bark_col(900, 2.1, .9); front = -math.pi / 2; half = sides // 2
    if stub: zs = [z for z in zs if z < stub] + [stub]   # the city's twin: cut off where its pocket's dark roof hides it
    for z in zs:
        row = []; w = mouth(z)
        for s in range(sides):
            th = 2 * math.pi * (s + .5) / sides; th = th if th <= math.pi else th - 2 * math.pi   # from the front, right or left
            ph = math.asin(clamp(w / R(z, front))); a = front + math.copysign(lerp(ph, math.pi - ph, abs(th) / math.pi), th); r = R(z, a)
            p = Vector((math.cos(a) * r, math.sin(a) * r, z)); cc = col(p, 0, a); char = smooth(34, 4, abs(p.x) - w) * smooth(HOLLOW_H * 1.35, HOLLOW_H * .6, z)
            row.append(k.vert(p, (cc[0] * (1 - char), cc[1] * (1 - .8 * char), char, 1)))
        rows.append(row)
    for r in range(len(rows) - 1):
        for s in range(sides):
            j = (s + 1) % sides
            if s in (sides - 1, half - 1) and zs[r] < HOLLOW_H: continue   # the two mouths
            k.face((rows[r][s], rows[r][j], rows[r + 1][j], rows[r + 1][s]), 0, [(s / sides * 5, zs[r] / 100), ((s + 1) / sides * 5, zs[r] / 100), ((s + 1) / sides * 5, zs[r + 1] / 100), (s / sides * 5, zs[r + 1] / 100)])
    # the passage: two charred walls from mouth to mouth, their roof closing over
    low = [i for i, z in enumerate(zs) if z <= HOLLOW_H]; m = 10; walls = []
    for e0, e1, sd in ((0, half - 1, 1), (sides - 1, half, -1)):
        g = []
        for i in low:
            A = Vector(k.v[rows[i][e0]]); B = Vector(k.v[rows[i][e1]]); row = [rows[i][e0]]
            for q in range(1, m):
                t = q / m; p = A.lerp(B, t); p.x += sd * (9 * math.sin(math.pi * t) + 3 * math.sin(t * 17 + i)) * (1 - .75 * zs[i] / HOLLOW_H); row.append(k.vert(p, (0., .1 + .08 * (1 - math.sin(math.pi * t)), 1., 1)))
            row.append(rows[i][e1]); g.append(row)
        for r in range(len(g) - 1):
            for q in range(m):
                f = (g[r][q], g[r][q + 1], g[r + 1][q + 1], g[r + 1][q]); k.face(f if sd < 0 else f[::-1], 0, [(q / m * 3, zs[r] / 100)] * 4)
        walls.append(g)
    for q in range(m): k.face((walls[0][-1][q], walls[0][-1][q + 1], walls[1][-1][q + 1], walls[1][-1][q]), 0, [(q / m * 3, 1.5)] * 4)
    if solid: return
    rng = random.Random(77); z = h * .34; a = 0.
    for i in range(26):
        zz = (stub or h) * rng.uniform(.07 if not stub else .18, .34 if not stub else .95); aa = rng.uniform(0, 6.28); ln = rng.uniform(60, 320); d = Vector((math.cos(aa), math.sin(aa), rng.uniform(-.3, .05))); q = UP * zz
        tube(k, [q, q + d * ln * .5 - UP * 4, q + d * ln - UP * ln * .18], [5, 3, .8], 5, lambda p, t, a_: (.95, .5, 0, 1), 0, cap=False); beard(k, rng, q + d * ln * .45 - UP * 4, d, rng.uniform(50, 120))
    while not stub and z < h * .98:
        t = (z / h - .34) / .66; bough(k, rng, UP * z, a, (520 * (1 - t) ** .8 * (.6 + .4 * smooth(0, .2, t)) + 50) * rng.uniform(.75, 1.15), .1 + .2 * t, .72 + .4 * t, 8 * (1 - .7 * t), mossy=.9 * (1 - t) ** 2); a += 2.399; z += lerp(58, 30, t)


def angd(a, b): return math.atan2(math.sin(a - b), math.cos(a - b))


def oldfir(k, solid=False):
    """The user's special Douglas fir at the trail's mouth by the craft (2026-12-15, their photographs from all round it): about a
    metre through, its foot flared, a gentle dog-leg lean low down; thick furrowed plates in a slight spiral, grey-white lichen
    blotches; a curtain of stringy yellow-green moss hanging round its moss side (local +X) from 1.5 to 6 m, deep cushion moss up
    its foot there beside a small fresh wound; a dark seam up one face; mossy dead limbs, then a crown high up.
    Vertex A on the bark: 1 bare, down to .4 lichen, under .3 raw wood. solid: the trunk alone, plain, for blocking."""
    rng = random.Random(1215); h = 4300.; sides = 24 if solid else 64; WOUND, SEAM = .95, 2.55
    centre = lambda z: Vector((24 * smooth(0, 650, max(z, 0)) + .005 * max(z, 0) - 10 * smooth(700, 1700, z), 9 * math.sin(max(z, 0) / 800.), z))

    def rad(z, a):
        zz = max(z, 0.); r = 52 * (1 - .86 * zz / h) * (1 + .5 * math.exp(-zz / 75.) * (1 + .35 * math.cos(3 * a + .7)) + .1 * math.exp(-zz / 320.))
        if solid: return r - 2
        ph = a * 11 + zz * .0016 + .55 * math.sin(zz * .006 + a * 3) + .3 * math.sin(zz * .017 - a * 5)   # plates between furrows, in a slight spiral
        r += 4.6 * (.6 + .4 * math.sin(zz * .013 + a * 5)) * smooth(h * .45, 0, zz) * (abs(math.sin(ph)) ** .35 - .8)
        return r + 7 * smooth(.35, .9, math.cos(a)) * smooth(170, 35, zz) * (.6 + .4 * lumps(math.cos(a) * 300, math.sin(a) * 300, zz * 3, 4))   # the cushion moss

    zs = [-30.] + [float(z) for z in range(0, 300, 15)] + [float(z) for z in range(300, 900, 30)] + [float(z) for z in range(900, 2000, 80)] + [float(z) for z in range(2000, int(h * .97), 220)]
    if solid: zs = [z for z in zs if z <= 1300]
    rows = []
    for z in zs:
        row = []; c = centre(z)
        for s in range(sides):
            a = 2 * math.pi * s / sides; r = rad(z, a); p = c + Vector((math.cos(a) * r, math.sin(a) * r, 0)); zz = max(z, 0.); fm = math.cos(a)   # fm: toward the moss side
            moss = clamp(1.2 * smooth(-.15, .2, math.sin(a - .55)) * smooth(.45, .85, fm) * smooth(165, 30 + 60 * lumps(a * 90, 0, zz * .7, 3), zz) + .32 * smooth(.2, .9, fm) * smooth(1000, 250, zz) * smooth(60, 160, zz) + .1 * smooth(300, 0, zz) + .18 * lumps(p.x * 3, p.y * 3, z * 1.2, 7) - .06)   # bark under the strands, cushion only at the foot
            lich = clamp(1.7 * lumps(p.x * 4.3, p.y * 4.3, z * 1.4, 5) - .25) * smooth(1500, 300, zz) * (1 - .75 * moss)
            seam = math.exp(-(angd(a, SEAM) * r / 5.) ** 2) * smooth(240, 330, zz) * smooth(720, 560, zz)
            shade = (.4 + .22 * lumps(p.x * 2, p.y * 2, z, 9)) * (1 - .8 * seam); alpha = 1 - .6 * lich
            w = (angd(a, WOUND) * r / 13.) ** 2 + ((zz - 62) / 17.) ** 2
            if w < 1: alpha = .1; moss *= w
            row.append(k.vert(p, (moss, shade, 0., alpha)))
        rows.append(row)
    tw = lambda z: max(z, 0) * .0016 / (2 * math.pi) * 3
    for r in range(len(rows) - 1):
        for s in range(sides):
            j = (s + 1) % sides; u0, u1 = s / sides * 3, (s + 1) / sides * 3; z0, z1 = zs[r], zs[r + 1]
            k.face((rows[r][s], rows[r][j], rows[r + 1][j], rows[r + 1][s]), 0, [(u0 + tw(z0), z0 / 100), (u1 + tw(z0), z0 / 100), (u1 + tw(z1), z1 / 100), (u0 + tw(z1), z1 / 100)])
    top = k.vert(centre(zs[-1]) + UP * (0 if solid else 20), (.3, .5, 0, 1))
    for s in range(sides): k.face((rows[-1][s], rows[-1][(s + 1) % sides], top), 0, [(0, 0), (.2, 0), (.1, .3)])
    if solid: return
    clumps = [(rng.gauss(0, .6), rng.triangular(160, 880, 330), rng.uniform(.6, 1.4)) for _ in range(34)] + [(rng.uniform(1.4, 4.9), rng.uniform(280, 780), .5) for _ in range(8)]
    for i in range(420):   # the hanging moss: strands in clumps round the moss side from 1.5 to 6 m (bark between), a few round the back
        ca, cz, cw = clumps[i % len(clumps)]; far = abs(angd(ca, 0.)) > 1.3; a = ca + rng.gauss(0, .16 * cw); z = cz + rng.gauss(0, 45 * cw)
        n = Vector((math.cos(a), math.sin(a), 0)); t = Vector((-n.y, n.x, 0)); p = centre(z) + n * (rad(z, a) + rng.uniform(2., 5.)); ln = rng.uniform(22, 70) * (.65 if far else 1.)
        card(k, p, -UP + n * rng.uniform(.08, .22) + t * rng.uniform(-.1, .1), t, ln, ln * rng.uniform(.25, .45), 1, MOSS, rng.uniform(1.05, 1.5), 0., 2, .05, n, rng.random())
    for i in range(15):   # dead limbs, mossed and bearded
        z = rng.uniform(420, 1700); a = rng.uniform(0, 6.283); ln = rng.uniform(40, 210); d = Vector((math.cos(a), math.sin(a), rng.uniform(-.3, .15))); q = centre(z) + d * rad(z, a) * .7
        tube(k, [q, q + d * ln * .5 - UP * 3, q + d * ln - UP * ln * .16], [4, 2.5, .6], 5, lambda p, t, a_: (.95, .5, 0, 1), 0, cap=False)
        if ln > 70: beard(k, rng, q + d * ln * rng.uniform(.35, .7) - UP * 3, d, rng.uniform(40, 95))
    z = 1750.; a = 0.
    while z < h * .98:
        t = (z - 1750.) / (h - 1750.); bough(k, rng, centre(z), a, (480 * (1 - t) ** .8 * (.6 + .4 * smooth(0, .2, t)) + 50) * rng.uniform(.75, 1.15), .1 + .2 * t, .72 + .4 * t, 7 * (1 - .7 * t), mossy=.85 * (1 - t) ** 2); a += 2.399; z += lerp(62, 30, t)


def bush(k, seed, cell, radius, height, count, size, leaves_flat=False):
    """A bush: woody stems from the foot, leaf cards set over a lumpy dome."""
    rng = random.Random(seed)
    for i in range(7):
        a = i * .9 + rng.random(); d = Vector((math.cos(a), math.sin(a), 0)); e = d * radius * rng.uniform(.3, .75) + UP * height * rng.uniform(.5, .85)
        tube(k, [Vector((0, 0, -6)) + d * 5, d * radius * .2 + UP * height * .35, e], [2.2, 1.5, .5], 4, lambda p, t, a_: (.2, .45, 0, 1), 0, cap=False)
    for i in range(count):
        u = (i + .5) / count; el = math.asin(clamp(u * 1.08 - .04)); a = i * 2.399 + rng.uniform(-.3, .3); lump = 1 + .22 * math.sin(a * 3 + seed) + .12 * math.sin(a * 5 + el * 4)
        o = Vector((math.cos(a) * math.cos(el), math.sin(a) * math.cos(el), math.sin(el))); depth = rng.uniform(.55, 1.); p = Vector((o.x * radius, o.y * radius, 0)) * lump * depth + UP * (height * (.12 + .86 * o.z * lump * depth))
        sh = lerp(.45, 1.1, depth) * lerp(.7, 1.1, o.z) * rng.uniform(.8, 1.15); sz = size * rng.uniform(.75, 1.2)
        if leaves_flat:   # a whorl seen from above: a level card, cupped, round its middle
            n = (o + UP * 1.1).normalized(); x = n.cross(Vector((math.sin(a * 5), math.cos(a * 5), .1))).normalized(); y = n.cross(x)
            card(k, p - x * sz * .5 + n * 3, x, y, sz, sz, 1, cell, sh, .12, 2, .18, n, rng.random())
        else:
            al = (o + UP * rng.uniform(.25, .9) + Vector((rng.uniform(-.4, .4), rng.uniform(-.4, .4), 0))).normalized(); sd = al.cross(Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), .4))).normalized()
            card(k, p - al * sz * .45, al, sd, sz, sz, 1, cell, sh, .16, 2, .16, (o + UP * .6).normalized(), rng.random())


def swordfern(k, seed):
    rng = random.Random(seed)
    for i in range(17):
        a = i * 2.399 + rng.uniform(-.2, .2); ln = rng.uniform(62, 98); lift = rng.uniform(.55, 1.5) if i > 6 else rng.uniform(1.2, 2.2); d = Vector((math.cos(a), math.sin(a), 0)); al = (d + UP * lift).normalized()
        card(k, d * 4, al, Vector((-d.y, d.x, 0)), ln, ln * .52, 1, SWORD, rng.uniform(.75, 1.15), .62, 5, .1, (UP + d * .4).normalized(), rng.random())


def wood_end(k, c, n, r, sides, rot=0., tint=(.5, .33, .18)):
    x = n.cross(UP if abs(n.z) < .9 else Vector((1, 0, 0))).normalized(); y = n.cross(x); mid = k.vert(c, (*tint, K(1))); ring = [k.vert(c + (x * math.cos(2 * math.pi * s / sides + rot) + y * math.sin(2 * math.pi * s / sides + rot)) * r, (*[t * .8 for t in tint], K(1))) for s in range(sides)]
    for s in range(sides): k.face((mid, ring[s], ring[(s + 1) % sides]), 1, [(.5, .5), (.5, .4), (.6, .4)])


def log(k, ln, r, seed, upright=False):
    d = UP if upright else Vector((1, 0, 0)); a = Vector((0, 0, 0 if upright else r)); n = 5; path = [a + d * ln * i / n + Vector((0, math.sin(i + seed) * r * .05, 0)) for i in range(n + 1)]
    tube(k, path, [r * (1 + .05 * math.sin(i * 2 + seed)) for i in range(n + 1)], 14, lambda p, t, a_: (.35 * clamp(math.sin(a_) + .3), .5, 0, 1), 0, .05, seed, cap=False, around=2)
    wood_end(k, path[-1], d, r * .99, 14); wood_end(k, path[0], -d, r * .99, 14)


def split(k, seed):
    """A split of firewood, 40 long, its quarter-round bark and two pale faces; along X."""
    rng = random.Random(seed); r = rng.uniform(7, 10); ln = rng.uniform(36, 44); n = 5; th = rng.uniform(1.3, 1.9); tint = (.46 * rng.uniform(.8, 1.1), .3, .17, K(1))
    for s in range(n):
        a0, a1 = th * s / n, th * (s + 1) / n; q = [k.vert((x, math.cos(a) * r, math.sin(a) * r), (.1, .5, 0, 1)) for x, a in ((0, a0), (ln, a0), (ln, a1), (0, a1))]; k.face(q, 0, [(a0, 0), (a0, .4), (a1, .4), (a1, 0)])
    for a in (0, th):
        q = [k.vert(p, tint) for p in ((0, 0, 0), (ln, 0, 0), (ln, math.cos(a) * r, math.sin(a) * r), (0, math.cos(a) * r, math.sin(a) * r))]; k.face(q, 1, [(0, 0), (0, .4), (r / 100, .4), (r / 100, 0)])
    for x in (0, ln):
        q = [k.vert((x, 0, 0), tint)] + [k.vert((x, math.cos(th * s / n) * r, math.sin(th * s / n) * r), tint) for s in range(n + 1)]; k.face(q, 1, [(.5, .5)] * len(q))


def ball(k, c, r, col, slot=0, seg=14, rings=9, shape=None):
    rows = []
    for i in range(rings + 1):
        th = math.pi * i / rings; row = []
        for s in range(seg):
            a = 2 * math.pi * s / seg; d = Vector((math.sin(th) * math.cos(a), math.sin(th) * math.sin(a), math.cos(th))); row.append(k.vert(c + Vector((d.x * r[0], d.y * r[1], d.z * r[2])), col(d) if callable(col) else col))
        rows.append(row)
    for i in range(rings):
        for s in range(seg): k.face((rows[i][s], rows[i + 1][s], rows[i + 1][(s + 1) % seg], rows[i][(s + 1) % seg]), slot)


def turn_neck(k):
    """The neck bent along its length so the bill points along the wall, toward the cabin's front door (+Y here), as in the photographs."""
    a = lambda x: math.radians(62) * smooth(6, 23, x)
    for i, p in enumerate(k.v):
        if p[0] <= 6: continue
        cx, cy, n = 6., 0., 40
        for j in range(n): b = a(6 + (p[0] - 6) * (j + .5) / n); cx += math.cos(b) * (p[0] - 6) / n; cy += math.sin(b) * (p[0] - 6) / n
        b = a(p[0]); k.v[i] = (cx - math.sin(b) * p[1], cy + math.cos(b) * p[1], p[2])


def goose(k, lid):
    """The Canada goose mount: an oval oak plaque in the YZ plane (its face toward +X), the black neck arching out and down, the
    white cheek patch, the bill. lid: only the near eye's eyelid, its pivot the goose's."""
    BLACK = (.012, .011, .012, K(9)); WHITE = (.62, .58, .5, K(9)); BILL = (.03, .032, .035, K(13)); eye = Vector((27.2, -3.75, 4.6))
    if lid:
        ball(k, eye + Vector((0, .15, 0)), (1.15, .85, 1.1), (.02, .018, .018, K(9)), 0, 12, 7); turn_neck(k); return
    for (ry, rz, x0, x1, col) in ((12, 17, 0, 1.6, (.2, .1, .05, K(1))), (10.6, 15.4, 1.6, 3, (.26, .14, .06, K(1)))):
        ring0 = []; ring1 = []
        for s in range(40):
            a = 2 * math.pi * s / 40; ring0.append(k.vert((x0, math.cos(a) * ry, math.sin(a) * rz), col)); ring1.append(k.vert((x1, math.cos(a) * ry * .97, math.sin(a) * rz * .97), col))
        for s in range(40): k.face((ring0[s], ring0[(s + 1) % 40], ring1[(s + 1) % 40], ring1[s]), 0)
        k.face(tuple(ring1), 0, [(k.v[i][1] / 100, k.v[i][2] / 100) for i in ring1])
    ball(k, Vector((3.4, 0, 1)), (2, 5.2, 5.8), (.2, .11, .05, K(1)))
    path = [Vector(p) for p in ((3, 0, 1), (7, 0, 4.5), (12, 0, 7.6), (17, 0, 8.6), (21.5, 0, 7.2), (25, 0, 5))]
    tube(k, path, [4.7, 4.1, 3.6, 3.5, 3.9, 4.2], 16, lambda p, t, a: BLACK, 0)
    head = lambda d: WHITE if abs(d.y) > .42 and -.75 < d.z < .42 and d.x < .25 else BLACK
    ball(k, Vector((26, 0, 4)), (5.6, 4., 4.4), head, 0, 28, 18)
    tube(k, [Vector((30, 0, 3.4)), Vector((33.5, 0, 1.2)), Vector((37, 0, -1.2)), Vector((39, 0, -2.4))], [2.7, 2.1, 1.55, .8], 12, lambda p, t, a: BILL, 0)
    for s in (-1, 1): ball(k, Vector((eye.x, eye.y * -s, eye.z)), (.8, .5, .8), (.012, .008, .006, K(13)), 0, 10, 7)
    turn_neck(k)
    ball(k, Vector((3.2, 0, -10.5)), (.7, 3.4, 2.5), (.3, .19, .09, K(1)))


def revolve(k, prof, seg, col, slot=0):
    rows = []
    for r, z in prof: rows.append([k.vert((math.cos(2 * math.pi * s / seg) * r, math.sin(2 * math.pi * s / seg) * r, z), col(r, z) if callable(col) else col) for s in range(seg)])
    for i in range(len(rows) - 1):
        for s in range(seg): k.face((rows[i][s], rows[i + 1][s], rows[i + 1][(s + 1) % seg], rows[i][(s + 1) % seg]), slot, [(s / seg * 11, prof[i][0] / 100), (s / seg * 11, prof[i + 1][0] / 100), ((s + 1) / seg * 11, prof[i + 1][0] / 100), ((s + 1) / seg * 11, prof[i][0] / 100)])


def saucer(k):
    """The round craft on the user's map: 3.6 m across, 1.5 high on three splayed legs, dull old metal, a blind dome, no way in."""
    M = (.32, .34, .35, K(13)); D = (.12, .13, .14, K(13)); G = (.03, .05, .055, K(13))
    revolve(k, [(0, 196), (22, 194), (41, 184), (54, 168), (60, 150)], 40, G); revolve(k, [(62, 152), (66, 149), (66, 144)], 40, D)
    revolve(k, [(64, 146), (110, 134), (152, 116), (176, 100), (181, 93), (176, 86)], 48, M); revolve(k, [(176, 88), (170, 84), (140, 72), (96, 60), (58, 54), (0, 53)], 48, M)
    revolve(k, [(60, 54), (54, 46), (30, 43), (0, 43)], 32, D)
    for i in range(22):
        a = 2 * math.pi * i / 22; ball(k, Vector((math.cos(a) * 160, math.sin(a) * 160, 112.5)), (4, 4, 2), (.2, .21, .22, K(13)), 0, 8, 5)
    for i in range(3):
        a = math.pi / 2 + i * 2.0944; d = Vector((math.cos(a), math.sin(a), 0)); tube(k, [d * 86 + UP * 66, d * 128 + UP * 22, d * 140 + UP * 2], [5, 4, 3.5], 8, lambda p, t, a_: D, 0); ball(k, d * 141 + UP * 1.5, (17, 17, 4), D, 0, 16, 6)


def cone(k):
    for i in range(4): ball(k, Vector((i * 1.5 - 2.2, 0, 1.5)), (1.3, 1.5 - .25 * abs(i - 1), 1.5 - .25 * abs(i - 1)), (.2, .11, .06, K(1)), 0, 7, 4)


def write(k, name, flip_inner=False):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.unit_settings.system = 'METRIC'; bpy.context.scene.unit_settings.scale_length = .01
    me = bpy.data.meshes.new(name); me.from_pydata(k.v, [], k.f); me.update(); used = sorted(set(k.m)); remap = {o: n for n, o in enumerate(used)}
    for i in used: me.materials.append(bpy.data.materials.new(k.slots[i]))
    uv = me.uv_layers.new(name='UVMap')
    for poly, slot, fu in zip(me.polygons, k.m, k.uv):
        poly.material_index = remap[slot]; poly.use_smooth = True
        for li, u in zip(poly.loop_indices, fu): uv.data[li].uv = u
    col = me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT')
    for i, c in enumerate(k.c): col.data[i].color = c
    if not flip_inner:
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    if k.n:   # the leaf cards' own normals
        me.update(); base = [Vector(v.normal) for v in me.vertices]; me.normals_split_custom_set_from_vertices([k.n.get(i, tuple(base[i])) for i in range(len(me.vertices))])
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); bpy.ops.object.select_all(action='DESELECT'); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    file = OUT / (name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(file), use_selection=True, object_types={'MESH'}, apply_unit_scale=True, axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='OFF', add_leaf_bones=False, path_mode='STRIP', colors_type='LINEAR')
    me.calc_loop_triangles(); rec = dict(file=file.name, triangles=len(me.loop_triangles), dimensions_cm=[round(float(d), 1) for d in ob.dimensions], slots=[m.name for m in me.materials], sha256=hashlib.sha256(file.read_bytes()).hexdigest().upper())
    REPORT.append(rec); print('CHUCK_CABIN_KIT', rec)


TREE = ['CabinBark', 'CabinNeedle']; PLANT = ['CabinBark', 'CabinLeaves']; WOOD = ['CabinBark', 'CabinSurface']; SURF = ['CabinSurface']


ONLY = [n.strip() for n in __import__('os').environ.get('CHUCK_CABIN_KIT_ONLY', '').split(',') if n.strip()]   # rebuild only these; the manifest keeps the rest


def build(name, slots, fn, *args, **kw):
    if ONLY and name not in ONLY: return
    k = Kit(slots); fn(k, *args); write(k, name, **kw)


build('SM_CabinFir0', TREE, fir, 3, 2700., 27., .4, 330.); build('SM_CabinFir1', TREE, fir, 8, 2350., 22., .34, 290.); build('SM_CabinFir2', TREE, fir, 15, 3000., 33., .46, 370., 22)
build('SM_CabinFirYoung0', TREE, fir, 21, 520., 7., .06, 150., 0); build('SM_CabinFirYoung1', TREE, fir, 27, 900., 11., .1, 210., 2)
build('SM_CabinHemlock0', TREE, hemlock, 5, 2500., 21., .2, 300.); build('SM_CabinHemlock1', TREE, hemlock, 12, 2050., 17., .16, 270.)
build('SM_CabinHemYoung0', TREE, hemlock, 23, 420., 5.5, .05, 130., 0); build('SM_CabinHemYoung1', TREE, hemlock, 31, 760., 8.5, .06, 180., 0)
build('SM_CabinPine0', TREE, whitepine, 4, 2850., 24., .36, 300.); build('SM_CabinPine1', TREE, whitepine, 9, 2400., 20., .3, 270.); build('SM_CabinPineYoung0', TREE, whitepine, 17, 560., 7., .08, 140., 0)
build('SM_CabinWindfall0', TREE, windfall, 3, 560., 27.); build('SM_CabinWindfall1', TREE, windfall, 8, 420., 21.); build('SM_CabinOldStump', ['CabinBark'], oldstump, 4, 44., 112.)
build('SM_CabinGiant', TREE, giant, False, flip_inner=True); build('SM_CabinGiantCollision', ['CabinBark'], giant, True, flip_inner=True); build('SM_CabinGiantStub', TREE, giant, False, 1640., flip_inner=True)
build('SM_CabinOldFir', TREE, oldfir); build('SM_CabinOldFirCollision', ['CabinBark'], oldfir, True)
build('SM_CabinHuckle0', PLANT, bush, 2, HUCKLE, 78., 120., 130, 66.); build('SM_CabinHuckle1', PLANT, bush, 6, HUCKLE, 105., 185., 190, 74.)
build('SM_CabinSalal', PLANT, bush, 4, SALAL, 75., 70., 80, 58.); build('SM_CabinRhodo', PLANT, bush, 12, RHODO, 120., 215., 190, 46., True)
build('SM_CabinSwordFern0', PLANT, swordfern, 1); build('SM_CabinSwordFern1', PLANT, swordfern, 5)
build('SM_CabinLog', WOOD, log, 200., 17., 1.); build('SM_CabinStump', WOOD, log, 42., 21., 3., True)
for i in range(3): build(f'SM_CabinSplit{i}', WOOD, split, 30 + i)
build('SM_CabinGoose', SURF, goose, False); build('SM_CabinGooseLid', SURF, goose, True); build('SM_CabinSaucer', SURF, saucer); build('SM_CabinCone', SURF, cone)
if ONLY:
    done = {r['file'] for r in REPORT}; REPORT = [r for r in json.loads((OUT / 'manifest.json').read_text(encoding='utf-8'))['assets'] if r['file'] not in done] + REPORT
(OUT / 'manifest.json').write_text(json.dumps(dict(blender='4.5.14', script='Tools/build_cabin_kit.py', assets=REPORT), indent=1), encoding='utf-8')
