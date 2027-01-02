"""Blender 4.5.14: the Collided Desert's orc (Claude, 2026-12-16; docs/regions/COLLIDED-DESERT.md, the opening four areas).

After the 2D game's PHASE-13.md section 4 ("desert orcs ... roughly comparable in size to the existing human-sized undead"): a
human-sized desert orc on the temple skeleton's own rig, so the skeleton's motion-capture clips drive it, built as signed distance
fields with the kit and helpers of Tools/build_phleg_creatures.py (imported, unchanged), as the redcap was
(Tools/build_fey_creatures.py):

* SK_Orc: broad, heavy-shouldered and long-armed; grey-green skin, a heavy brow, a flat broad nose, small deep-set eyes (a faint
  amber glow), two lower tusks out over the lip, pointed swept ears, a black topknot; a leather harness crossed over a bare chest,
  a wide belt and a kilt of hanging leather strips, bone charms on a cord, leather bracers, wrapped shins and rag-bound feet, and a
  crude bone club in the right fist.

Weights: as the redcap's (every primitive belongs to a bone). Colour: vertex colour RGB the albedo with its occlusion, A the glow
(eyes). The game's material is the Phlegethos creatures' (M_PhlegCreature) with an instance of its own.

blender --background --factory-startup --python Tools/build_desert_creatures.py -- [--review DIR]
  -> SourceAssets/Enemies/Desert/SK_Orc.fbx and creatures.json (its UV scale, cm per UV unit)
"""
from pathlib import Path
import importlib.util
import json
import math
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
def arg(name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default
REVIEW = arg('--review')

_spec = importlib.util.spec_from_file_location('phleg_creatures', ROOT / 'Tools/build_phleg_creatures.py')
P = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(P)
P.OUT = ROOT / 'SourceAssets/Enemies/Desert'
P.REVIEW = REVIEW
import sdf_kit as K  # noqa: E402,F401
from sdf_kit import Balls, Ellipsoids, fbm, smooth  # noqa: E402
Body, ell, V3, lin = P.Body, P.ell, P.V3, P.lin
H, T, along, dirn = P.H, P.T, P.along, P.dirn
MANIFEST = {}

ORC_EYES = [V3(13.6, 4.4, 166.2), V3(13.6, -4.4, 166.2)]
CLUB_GRIP = None


def norm(v):
    v = np.asarray(v, float); return v / np.linalg.norm(v)


def orc_body():
    B = Body(tag_reach=.6)
    # The trunk: heavy hips, a thick waist, a deep barrel chest and great sloping trapezius up to the neck.
    B.ells('pelvis', [ell((0, 0, 99), (16, 19, 14))], tag='kilt', k=4)
    B.ells('spine_01', [ell((4, 0, 109), (16, 19, 14))], k=5)
    B.ells('spine_02', [ell((4, 0, 122), (17, 21.5, 14))], k=5)
    B.ells('spine_03', [ell((5, 0, 136), (17, 24, 15)), ell((-5, 0, 142), (13, 21, 12))], k=5)
    for s, S in ((1, 'l'), (-1, 'r')):
        B.balls(f'clavicle_{S}', [V3(-1, 21 * s, 144)], [11.5], k=5)                       # the shoulders' mass
        B.ells('spine_03', [ell((-3, s * 11, 148), (9, 9, 6), V3(.2, s * .5, 1))], k=4)   # trapezius up to the neck
        B.ells('spine_03', [ell((12, s * 9.5, 136), (6, 10, 8))], k=4)                     # the chest's slabs
    # The belly's muscle and a little gut.
    B.ells('spine_01', [ell((13, 0, 112), (7, 13, 9))], k=4)
    # Neck: short and thick; the head: a broad jaw, heavy brow, flat nose, the tusks, swept ears.
    B.tube('neck_01', [V3(-1, 0, 146), V3(3, 0, 153), V3(5, 0, 158)], [10.5, 9.5, 9], k=4)
    B.ells('head', [ell((5, 0, 167), (11.5, 10.5, 11.5)), ell((9, 0, 159), (9.5, 10.5, 7))], k=4)
    B.ells('head', [ell((13, 0, 170), (3.8, 10.5, 2.8))], k=2.5)                             # the brow ridge
    B.ells('head', [ell((16, 0, 162.5), (3.4, 4.2, 3.4))], k=2.)                             # the broad flat nose
    for s in (1, -1):
        B.balls('head', [V3(16.6, s * 2.6, 161.2)], [1.6], k=.8)                             # its nostrils' wings
        B.ells('head', [ell((11.5, s * 7.5, 162.5), (4, 3.8, 3.6))], k=2.5)                  # cheekbones
        ear = [V3(1, s * 9.8, 166), V3(-4, s * 15, 168.5), V3(-10, s * 20, 172)]
        B.tube('head', ear, [3.4, 2.1, .3], k=1.4)
    # Eyes sunk under the brow.
    B.sub(Balls('sub', .8, [e + V3(.6, 0, 0) for e in ORC_EYES], [2.2, 2.2]))
    B.balls('head', ORC_EYES, [1.7, 1.7], tag='eye', k=.25)
    # The jaw: wide, underslung; the mouth a hard line; two tusks up from it over the upper lip, and smaller teeth between.
    B.ells('jaw', [ell((11, 0, 155), (7.5, 10.5, 4.8))], k=3)
    B.ells('jaw', [ell((16.6, 0, 157.6), (1.5, 6.6, 1.1))], tag='mouth', k=.6)
    for s in (1, -1):
        base = V3(16.4, s * 5.2, 156.4)
        B.tube('jaw', [base, base + V3(1.1, s * .5, 3.4), base + V3(1.2, s * .9, 6.2)], [1.35, 1., .2], tag='tooth', k=.2)
    for i in range(4):
        y = -2.4 + i * 1.6
        B.tube('jaw', [V3(17, y, 157), V3(17.2, y, 158.2)], [.6, .2], tag='tooth', k=.1)
    # The topknot: shaved sides, a band of hair back over the crown gathered into a tail at the back.
    B.ells('head', [ell((1, 0, 176), (9, 5.5, 3.2))], tag='hair', k=1.6)
    knot = P.catmull([V3(-6, 0, 176), V3(-11, 0, 178), V3(-15, 0, 173), V3(-17, 0, 164), V3(-17, 0, 154)], 20)
    B.tube('head', knot, 4.2 * (1 - np.linspace(0, 1, 20)) ** .7 + 1., tag='hair', k=1.8)
    B.ells('head', [ell((-10.5, 0, 177.5), (2.6, 3.4, 2.6))], tag='cord', k=.6)
    # Arms: thick, long, with big hands (the skeleton's clips reach for something at its feet).
    for S in 'lr':
        P.limb(B, f'upperarm_{S}', 9.2, 7.4, ext0=2)
        mid = along(f'upperarm_{S}', .45)
        B.ells(f'upperarm_{S}', [ell(mid, (5.5, 5.5, 9), dirn(f'upperarm_{S}'))], k=3)          # the biceps
        P.limb(B, f'lowerarm_{S}', 7.6, 5.4)
        B.ells(f'lowerarm_{S}', [ell(along(f'lowerarm_{S}', .3), (6, 6, 10), dirn(f'lowerarm_{S}'))], k=3)
        P.limb(B, f'lowerarm_{S}', 6.2, 5.6, tag='bracer', k=1.2, ext0=-10)                     # the leather bracer
        P.limb(B, f'hand_{S}', 4.4, 4.0)
        B.ells(f'hand_{S}', [ell(along(f'hand_{S}', .6), (3.2, 5., 5.4), dirn(f'hand_{S}'))], k=2)
        for f in ('thumb', 'index', 'middle', 'ring', 'pinky'):
            for j, r0, r1 in ((1, 1.8, 1.5), (2, 1.5, 1.3), (3, 1.3, 1.)):
                b = f'{f}_0{j}_{S}'
                B.tube(b, [H(b), T(b)], [r0, r1], k=.7)
            b = f'{f}_03_{S}'
            B.tube(b, [T(b) - dirn(b) * .4, T(b) + dirn(b) * 1.2], [.95, .3], tag='claw', k=.3)
    # The harness: two straps crossed over the chest and back, a ring where they cross, and the wide belt.
    for s in (1, -1):
        B.tube('spine_03', [V3(-4, s * 17, 150), V3(15, s * 6, 135), V3(17, -s * 6, 121), V3(10, -s * 15, 106)], [2.6, 2.6, 2.6, 2.6], tag='strap', k=.8)
        B.tube('spine_03', [V3(-4, s * 17, 150), V3(-16, s * 6, 135), V3(-17, -s * 6, 121), V3(-10, -s * 15, 106)], [2.6, 2.6, 2.6, 2.6], tag='strap', k=.8)
    B.balls('spine_02', [V3(17.5, 0, 128)], [3.2], tag='iron', k=.5)
    B.ells('pelvis', [ell((1, 0, 104), (18, 21, 4.5))], tag='belt', k=1.2)
    B.ells('pelvis', [ell((19, 0, 104), (2, 5, 4))], tag='iron', k=.5)                          # the buckle
    # Bone charms on a cord round the neck.
    rng = np.random.default_rng(41)
    for i in range(7):
        a = math.radians(-60 + i * 20); p = V3(13 + 4 * math.cos(a), 11 * math.sin(a), 146 - 3 * math.cos(a))
        B.tube('spine_03', [p, p + V3(1.2, 0, -rng.uniform(3, 5.5))], [1.1, .5], tag='bone', k=.3)
    # The kilt: leather strips hanging from the belt all round, longer behind, clear of the thighs' swing in front.
    for i in range(16):
        a = math.radians(i * 22.5 + rng.uniform(-4, 4)); top = V3(1 + 17 * math.cos(a), 20 * math.sin(a), 101)
        front = max(math.cos(a), 0); L = rng.uniform(22, 30) * (1 - .45 * front)
        out = norm([math.cos(a), math.sin(a), 0])
        B.tube('pelvis', [top, top + out * 2.5 + V3(0, 0, -L * .5), top + out * 3.5 + V3(0, 0, -L)], [4.2, 3.6, 2.4], tag='kilt', k=1.6)
    # Legs: heavy thighs, wrapped shins, rag-bound feet.
    for s, S in ((1, 'l'), (-1, 'r')):
        P.limb(B, f'thigh_{S}', 11.5, 8.6, ext0=3)
        B.ells(f'thigh_{S}', [ell(along(f'thigh_{S}', .4) + V3(2.5, 0, 0), (7, 7, 13), dirn(f'thigh_{S}'))], k=3)
        P.limb(B, f'calf_{S}', 7.6, 5.4)
        B.ells(f'calf_{S}', [ell(along(f'calf_{S}', .3) + V3(-2.5, 0, 0), (6, 6, 11), dirn(f'calf_{S}'))], k=3)
        P.limb(B, f'calf_{S}', 7.0, 6.2, tag='wrap', k=1.3, ext0=-18)
        B.tube(f'foot_{S}', [H(f'foot_{S}') + V3(0, 0, -2), along(f'foot_{S}', .7) + V3(0, 0, -1.5)], [6.4, 5.4], tag='wrap', k=2.5)
        B.tube(f'ball_{S}', [H(f'ball_{S}') + V3(0, 0, -.5), T(f'ball_{S}') + V3(1, 0, -.2)], [4.8, 3.8], k=2)
    # The club: a long bone (a great beast's thighbone), its knob forward-down from the right fist.
    g = along('hand_r', .6)
    d = norm(np.cross(dirn('hand_r'), V3(0, 0, 1)) * -1 + V3(0, 0, -.25))
    shaft = [g - d * 8, g + d * 14, g + d * 34, g + d * 52]
    B.tube('hand_r', shaft, [2.4, 2.6, 3.4, 4.2], tag='club', k=.8)
    B.balls('hand_r', [g + d * 55 + V3(0, 2.5, 0), g + d * 55 - V3(0, 2.5, 0)], [5.4, 5.0], tag='club', k=1.2)
    B.balls('hand_r', [g - d * 9], [3.0], tag='club', k=.8)
    B.disp(lambda Q: .22 * fbm(Q / 1.8, 2, 81) + .3 * fbm(Q / 6., 2, 83))
    return B


def orc_look(body, ops, V, N):
    tags = body.tag_mask(V)
    convex = np.clip(P.laplacian(ops, V, 2.) * 3., -1, 1)
    n1 = fbm(V / 9., 2, 5) * .5 + .5; n2 = fbm(V / 2.4, 2, 9) * .5 + .5
    skin = lin(140, 150, 104)[None] * (.85 + .3 * n1[:, None])        # grey-green, mottled (2026-12-17: was 104,116,82 and read black in the late light)
    col = skin.copy()
    def put(tag, c):
        nonlocal col
        m = tags.get(tag, np.zeros(len(V)))[:, None]; col = col * (1 - m) + c * m
    put('kilt', lin(92, 66, 44)[None] * (.65 + .5 * n2[:, None]))
    put('strap', lin(70, 48, 32)[None] * (.75 + .4 * n2[:, None]))
    put('belt', lin(60, 42, 28)[None] * (.75 + .4 * n2[:, None]))
    put('bracer', lin(84, 60, 40)[None] * (.75 + .4 * n2[:, None]))
    put('wrap', lin(146, 128, 98)[None] * (.75 + .45 * (np.sin(V[:, 2] * 1.4 + V[:, 0]) * .5 + .5)[:, None]))
    put('hair', lin(26, 22, 20)[None] * (.8 + .3 * n2[:, None]))
    put('cord', lin(120, 30, 24)[None])
    put('iron', lin(84, 80, 76)[None] * (.7 + .4 * n2[:, None]))
    put('bone', lin(214, 200, 168)[None] * (.8 + .25 * n2[:, None]))
    put('club', lin(206, 190, 156)[None] * (.75 + .3 * n1[:, None]))
    put('tooth', lin(226, 212, 172)[None])
    put('claw', lin(44, 38, 30)[None])
    put('mouth', lin(30, 16, 14)[None])
    put('eye', lin(255, 176, 60)[None])
    # Dust low on the legs and kilt, scars pale on the convex muscle, dark in the folds.
    dust = smooth(70, 20, V[:, 2])[:, None]
    col = col * (1 - .4 * dust) + lin(176, 150, 112)[None] * (.4 * dust)
    hi = smooth(.05, .6, convex)[:, None]; lo = smooth(-.05, -.6, convex)[:, None]
    col = col * (1 - .25 * hi) + col * 1.45 * (.25 * hi)
    col = col * (1 - .3 * lo) + lin(26, 24, 18)[None] * (.3 * lo)
    ao = P.sdf_ao(V, N, ops)
    col = col * (.55 + .45 * ao)[:, None]
    alpha = tags.get('eye', np.zeros(len(V))) * .7
    return col, alpha


def knight_body():
    """(2026-12-22, E5 the courtyard) a knight in full plate over a short crimson tabard, a longsword drawn in the right fist.
    The whole body is armour: no skin shows (the visor is down). Plates are separate shells joined with small blends so their
    edges read as edges; the lames at the waist and the shoulder's stacked cops keep a hairline crease between them."""
    B = Body(tag_reach=.5)
    S_ = 'steel'
    # The cuirass: breastplate and backplate (the surcoat hides most of it).
    B.ells('spine_03', [ell((7, 0, 134), (15.5, 21, 15))], tag=S_, k=1.)
    B.ells('spine_03', [ell((-2, 0, 136), (7.5, 19, 13))], tag=S_, k=1.)
    B.ells('spine_02', [ell((6, 0, 121), (14.5, 19.5, 9))], tag=S_, k=1.2)
    # Gorget round the neck, a little flared.
    B.tube('neck_01', [V3(0, 0, 145), V3(3, 0, 151), V3(5, 0, 155)], [11, 9.6, 9.2], tag=S_, k=.8)
    # The helm: a rounded bascinet with a pointed visor down; a dark slit across the eyes; breaths on the right cheek; a plume.
    B.ells('head', [ell((4.5, 0, 168.5), (12.8, 11.6, 14.2))], tag=S_, k=1.)
    B.ells('head', [ell((12.5, 0, 163.5), (8.5, 9.6, 9.5))], tag=S_, k=1.6)
    B.ells('head', [ell((18.5, 0, 163.0), (4.5, 3.4, 6.5))], tag=S_, k=1.6)                  # the visor's snout
    B.sub(Ellipsoids('sub', .5, [ell((19.2, 0, 169.4), (5.5, 9.8, .8))]))
    B.ells('head', [ell((14.6, 0, 169.4), (3.0, 9.4, .7))], tag='slit', k=.2)
    for j in range(3):
        for i in range(3):
            B.sub(Balls('sub', .3, [V3(18.4 - j * 1.4, -4.2 - i * 1.6, 161.5 - j * 1.8)], [.55]))
    B.ells('head', [ell((-1, 0, 181), (2.2, 1.4, 2.5))], tag=S_, k=.6)                        # the plume's socket
    plume = P.catmull([V3(-1, 0, 182), V3(-6, 0, 188), V3(-15, 0, 187), V3(-24, 0, 178), V3(-28, 0, 166)], 20)
    B.tube('head', plume, 4.8 * np.sin(np.linspace(.25, 2.9, 20)) ** .8 + .6, tag='plume', k=1.5)
    # Shoulders: three stacked cops falling outward, the upper arm's cannon, the couter's wing at the elbow, the gauntlets.
    for s, S in ((1, 'l'), (-1, 'r')):
        c0 = H(f'upperarm_{S}')
        for i, (r, dz, dy) in enumerate(((12.5, 3.5, 0.), (11., -2.5, 2.2), (9.6, -8., 3.6))):
            B.ells(f'clavicle_{S}' if i == 0 else f'upperarm_{S}', [ell(c0 + V3(0, s * dy, dz), (r * 1.05, r, r * .72))], tag=S_, k=.35)
        P.limb(B, f'upperarm_{S}', 7.8, 6.9, tag=S_, k=.8, ext0=-4)
        e = T(f'upperarm_{S}')
        B.balls(f'lowerarm_{S}', [e], [6.8], tag=S_, k=.6)
        B.ells(f'lowerarm_{S}', [ell(e + V3(-2.5, s * 3, 0), (2.2, 6.0, 6.5))], tag=S_, k=.5)
        P.limb(B, f'lowerarm_{S}', 6.6, 5.4, tag=S_, k=.8, ext0=-5)
        B.tube(f'hand_{S}', [H(f'hand_{S}') - dirn(f'hand_{S}') * 5, H(f'hand_{S}') + dirn(f'hand_{S}') * .5], [5.4, 6.9], tag=S_, k=.4)   # the cuff
        P.limb(B, f'hand_{S}', 4.6, 4.2, tag=S_)
        B.ells(f'hand_{S}', [ell(along(f'hand_{S}', .6), (3.4, 5.2, 5.6), dirn(f'hand_{S}'))], tag=S_, k=1.5)
        for f in ('thumb', 'index', 'middle', 'ring', 'pinky'):
            for j, r0, r1 in ((1, 2.0, 1.8), (2, 1.8, 1.6), (3, 1.6, 1.2)):
                b = f'{f}_0{j}_{S}'
                B.tube(b, [H(b), T(b)], [r0, r1], tag=S_, k=.5)
    # A crimson surcoat over the cuirass (a short skirt the thighs swing under), the belt, a gold cross on the breast.
    B.ells('spine_03', [ell((7, 0, 133), (16.8, 22.0, 15.8))], tag='tabard', k=3.)            # the surcoat over the cuirass, one garment
    B.ells('spine_02', [ell((5.5, 0, 120), (15.8, 20.8, 10.5))], tag='tabard', k=3.)
    B.ells('spine_01', [ell((4, 0, 110), (16.2, 21.0, 7))], tag='tabard', k=3.)
    B.ells('pelvis', [ell((2, 0, 95), (18.8, 22.8, 11))], tag='tabard', k=3.)                 # its short skirt
    B.ells('pelvis', [ell((2, 0, 105), (20.2, 24.2, 2.4))], tag='belt', k=.5)
    B.ells('pelvis', [ell((22.0, 0, 105), (1.4, 3.4, 2.8))], tag='gold', k=.3)
    B.ells('spine_03', [ell((23.5, 0, 131), (.9, 2.2, 10))], tag='gold', k=.4)                 # a gold cross on the breast
    B.ells('spine_03', [ell((23.4, 0, 135.5), (.9, 7.5, 2.0))], tag='gold', k=.4)
    # Legs: cuisses, the poleyns' cops and fans, greaves, the sabatons' lames.
    for s, S in ((1, 'l'), (-1, 'r')):
        P.limb(B, f'thigh_{S}', 10.6, 8.4, tag=S_, k=.9, ext0=1)
        kn = T(f'thigh_{S}')
        B.balls(f'calf_{S}', [kn + V3(2.5, 0, 0)], [6.9], tag=S_, k=.5)
        B.ells(f'calf_{S}', [ell(kn + V3(1.5, s * 4.2, 0), (5.5, 2.2, 6.2))], tag=S_, k=.5)
        P.limb(B, f'calf_{S}', 7.2, 5.8, tag=S_, k=.8, ext0=-5)
        B.ells(f'calf_{S}', [ell(along(f'calf_{S}', .32) + V3(2.4, 0, 0), (5.0, 6.4, 11), dirn(f'calf_{S}'))], tag=S_, k=1.5)
        f0, f1 = H(f'foot_{S}'), along(f'foot_{S}', .8)
        for i in range(4):
            t = i / 3
            p = f0 + (f1 - f0) * t + V3(0, 0, -2.2 - .4 * i)
            B.ells(f'foot_{S}' if i < 3 else f'ball_{S}', [ell(p, (5.0, 5.3 - .3 * i, 4.4 - .5 * i))], tag=S_, k=.3)
        B.tube(f'ball_{S}', [H(f'ball_{S}') + V3(0, 0, -.8), T(f'ball_{S}') + V3(2.5, 0, -.6)], [4.0, 2.4], tag=S_, k=.6)
    # The scabbard on the left hip, empty, and the longsword drawn in the right fist: knight_arms(), real edges (2027-01-02).
    B.disp(lambda Q: .06 * fbm(Q / 2.5, 2, 91))
    return B


def knight_arms(uv_cm):
    """(2027-01-02, the user: "make the knights swords look better") The longsword and its scabbard as meshes, not fields, so the
    edges are edges: a flat tapering blade with a ridge, ground bevels and a fuller two thirds down it, a gilt guard with flared,
    drooping ends and a small langet over the blade, a grip bound in leather and twisted wire, a wheel pommel with a crimson face;
    the scabbard flat leather with a gilt throat, two hanging bands and a chape. The grip's line and the point (94 cm from the fist)
    are where they were: the game reads them (TempleSkeleton.cpp). The blade has its own slot, polished (MI_KnightBlade)."""
    import bpy
    steel, bright, dark = lin(214, 214, 212)[0:3], lin(244, 244, 241)[0:3], lin(120, 121, 124)[0:3]
    gold, hide, wire, red = lin(236, 196, 104)[0:3], lin(44, 27, 18)[0:3], lin(176, 134, 62)[0:3], lin(128, 14, 20)[0:3]
    rng = np.random.default_rng(7); made = []
    def mesh(name, rows, cols, metal, bone, slot, cap=True, flat=False):
        """rows: (n, m, 3) closed sections in turn; cols: (n, m, 3) or one colour; metal: one or (n, m)."""
        R = np.asarray(rows, float); n, m = R.shape[:2]
        C = np.broadcast_to(np.asarray(cols, float), (n, m, 3)).reshape(-1, 3); A = np.broadcast_to(np.asarray(metal, float), (n, m)).ravel()
        V = R.reshape(-1, 3); F = [(i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j) for i in range(n - 1) for j in range(m)]
        if cap: F += [tuple(range(m))[::-1], tuple((n - 1) * m + j for j in range(m))]
        me = bpy.data.meshes.new(name); me.from_pydata(V.tolist(), [], F); me.validate()
        import bmesh
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
        for p in me.polygons: p.use_smooth = not flat
        ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
        P.set_colours(ob, C, A)
        uv = me.uv_layers.new(name='UVMap')
        girth = np.linalg.norm(np.roll(R, -1, 1) - R, axis=2).sum(1).max(); run = np.r_[0, np.linalg.norm(np.diff(R.mean(1), axis=0), axis=1).cumsum()]
        for l in me.loops: i, j = divmod(l.vertex_index, m); uv.data[l.index].uv = (run[i] / uv_cm, girth * j / m / uv_cm)
        ob.vertex_groups.new(name=bone).add(range(len(V)), 1., 'REPLACE'); P.add_material(ob, slot); made.append(ob)
    g = along('hand_r', .6); d = norm(np.cross(dirn('hand_r'), V3(0, 0, 1)) * -1 + V3(0, 0, -.25)); side = norm(np.cross(d, V3(0, 0, 1))); up = norm(np.cross(side, d))
    at = lambda s, x, y: g + d * s + side * x + up * y
    # The blade: edge, bevel, ridge, the fuller's lip and floor, mirrored on both faces.
    rows, cols = [], []
    for t in np.r_[np.linspace(0, .84, 30), np.linspace(.86, .995, 12)]:
        w = 3.05 - 1.25 * t; th = .52 - .22 * t
        if t > .84: q = (t - .84) / .16; w *= max(.02, 1 - q ** 1.5); th *= max(.12, 1 - .8 * q)
        full = float(np.clip((.66 - t) / .06, 0, 1)); fw = .82 - .35 * t; floor = th - .24 * full
        half = [(w, 0.), (w * .8, th * .42), (fw * 1.35, th), (fw, floor + .1 * full), (0., floor), (-fw, floor + .1 * full), (-fw * 1.35, th), (-w * .8, th * .42)]
        sec = half + [(-x, -y) for x, y in half]
        rows.append([at(7.2 + 86.8 * t, x, y) for x, y in sec])
        tone = 1 + .05 * rng.standard_normal()
        face = [bright, steel, steel * 1.04, steel * (1 - .45 * full) + dark * .45 * full, steel * (1 - .7 * full) + dark * .7 * full, steel * (1 - .45 * full) + dark * .45 * full, steel * 1.04, steel]
        cols.append([np.clip(c * tone, 0, 1) for c in face + face])
    mesh('blade', rows, cols, .4, 'hand_r', 'Blade', flat=True)   # (satin, not a mirror: in the yard's shade a mirror was black or sky blue)
    # The guard: a bar with a waist, its ends flared and drooping toward the point; the langet over the blade's root.
    def ring(c, a, b, ra, rb, k=12, p=.8):
        u = np.arange(k) / k * 2 * math.pi; f = lambda v: np.sign(v) * np.abs(v) ** p
        return [c + a * (ra * f(math.cos(x))) + b * (rb * f(math.sin(x))) for x in u]
    rows = []
    for x in np.linspace(-11.6, 11.6, 33):
        e = abs(x) / 11.6; r = .78 + .25 * (1 - e) ** 3 + .75 * max(0., (e - .72) / .28) ** 1.6; r *= 1 if e < .985 else .55
        rows.append(ring(at(6.2 + 1.7 * e ** 2.4, x, 0), d, up, r, r * .95))
    mesh('guard', rows, gold * .96, .6, 'hand_r', 'Skin')
    mesh('langet', [ring(at(s, 0, 0), side, up, a, b) for s, a, b in ((5.1, 1.5, 1.25), (6.2, 1.75, 1.45), (7.6, 1.5, 1.2), (9.4, .95, .8), (11., .25, .62))], gold, .6, 'hand_r', 'Skin')
    # The grip: leather, waisted, a wire wound round it in a steep twist.
    rows, cols, met = [], [], []
    for s in np.linspace(-9., 5.4, 73):
        r = 1.5 + .22 * math.cos((s + 1.8) / 7.2 * math.pi) * -1; u = np.arange(14) / 14 * 2 * math.pi
        wind = np.exp(-((np.mod(u / (2 * math.pi) + s / 1.55, 1.) - .5) / .11) ** 2)
        rows.append([at(s, math.cos(a) * (r * 1.06 + .12 * k), math.sin(a) * (r * .88 + .12 * k)) for a, k in zip(u, wind)])
        cols.append([hide * (1 - k) + wire * k for k in wind]); met.append(.85 * wind)
    mesh('grip', rows, cols, met, 'hand_r', 'Skin')
    # The pommel: a wheel on edge, its rim rounded, a crimson face each side with a gilt boss.
    pc = g - d * 11.3; rows, cols, met = [], [], []
    for y, r, c, mt in ((-1.55, .05, gold, .6), (-1.5, .75, gold, .6), (-1.2, .9, gold, .6), (-1.12, .95, red, .1), (-1.12, 1.95, red, .1), (-1.15, 2.05, gold, .6), (-1.3, 2.35, gold, .6), (-.8, 2.95, gold, .6),
                        (0., 3.1, gold, .6), (.8, 2.95, gold, .6), (1.3, 2.35, gold, .6), (1.15, 2.05, gold, .6), (1.12, 1.95, red, .1), (1.12, .95, red, .1), (1.2, .9, gold, .6), (1.5, .75, gold, .6), (1.55, .05, gold, .6)):
        rows.append([pc + up * y + d * (r * math.cos(a)) + side * (r * math.sin(a)) for a in np.arange(24) / 24 * 2 * math.pi]); cols.append([c] * 24); met.append([mt] * 24)
    mesh('pommel', rows, cols, met, 'hand_r', 'Skin')
    mesh('peen', [ring(g - d * s, side, up, r, r, 10, 1.) for s, r in ((14.1, .85), (14.7, .8), (15.2, .35))], gold, .6, 'hand_r', 'Skin')
    # The scabbard on the left hip, empty: flat, its throat, two bands and chape gilt.
    a, b = V3(-1, 22.2, 105), V3(-19, 25, 50); ax = norm(b - a); L = np.linalg.norm(b - a); wide = norm(np.cross(ax, V3(0, 1, 0))); thin = np.cross(ax, wide)
    def sheath(name, lo, hi, grow, c, mt, steps=10):
        rows = []
        for t in np.linspace(lo, hi, steps):
            w = 3.5 - .9 * t; rows.append(ring(a + ax * L * t, wide, thin, w + grow, 1.25 - .25 * t + grow, 16, .9))
        mesh(name, rows, c, mt, 'pelvis', 'Skin')
    sheath('sheath', 0., 1., 0., hide * 1.15, 0., 24); sheath('throat', -.012, .075, .28, gold, .6, 4); sheath('band1', .19, .225, .24, gold, .6, 3); sheath('band2', .42, .455, .24, gold, .6, 3); sheath('chape', .87, 1.015, .26, gold, .6, 5)
    mesh('chapetip', [ring(a + ax * L * (1.01 + .03 * t), wide, thin, (2.9 - 1.9 * t), 1.25 - .5 * t, 16, .9) for t in np.linspace(0, 1, 5)], gold, .6, 'pelvis', 'Skin')
    return made


def knight_look(body, ops, V, N):
    tags = body.tag_mask(V)
    convex = np.clip(P.laplacian(ops, V, 2.) * 3., -1, 1)
    n1 = fbm(V / 7., 2, 15) * .5 + .5; n2 = fbm(V / 1.6, 2, 19) * .5 + .5
    col = lin(168, 170, 172)[None] * (.86 + .22 * n1[:, None])                  # steel, unevenly polished
    alpha = np.ones(len(V))                                                      # A: metal (the knight's material reads it)
    def put(tag, c, metal):
        nonlocal col, alpha
        m = tags.get(tag, np.zeros(len(V)))
        col = col * (1 - m[:, None]) + c * m[:, None]; alpha = alpha * (1 - m) + metal * m
    put('blade', lin(196, 198, 200)[None] * (.95 + .08 * n2[:, None]), 1.)
    put('tabard', lin(122, 18, 24)[None] * (.75 + .35 * n2[:, None]), 0.)
    put('plume', lin(150, 26, 30)[None] * (.7 + .4 * n2[:, None]), 0.)
    put('belt', lin(54, 36, 24)[None] * (.75 + .4 * n2[:, None]), 0.)
    put('grip', lin(40, 28, 20)[None], 0.)
    put('gold', lin(214, 160, 60)[None] * (.85 + .2 * n1[:, None]), .95)
    put('slit', lin(6, 6, 8)[None], 0.)
    # The desert's dust settles low on the sabatons and greaves; edges brighter, folds darker.
    dust = smooth(40, 4, V[:, 2])[:, None]
    col = col * (1 - .35 * dust) + lin(170, 140, 100)[None] * (.35 * dust)
    alpha = alpha * (1 - .5 * dust[:, 0])
    hi = smooth(.05, .6, convex)[:, None]; lo = smooth(-.05, -.6, convex)[:, None]
    col = col * (1 - .2 * hi) + col * 1.35 * (.2 * hi)
    col = col * (1 - .35 * lo) + lin(30, 28, 26)[None] * (.35 * lo)
    ao = P.sdf_ao(V, N, ops)
    col = col * (.55 + .45 * ao)[:, None]
    return col, alpha


def build(name, body_fn, look_fn, rig, arms=None):
    body = body_fn()
    ob, V = P.field_object(name, body, .55, .3, look_fn)
    P.add_weights(ob, body.weights(V))
    MANIFEST[name] = {'uv_cm': round(P.unwrap(ob), 2)}
    P.add_material(ob, 'Skin')
    if arms:
        P.select_only(ob, *arms(MANIFEST[name]['uv_cm']))
        import bpy
        ob.data.uv_layers.active.name = 'UVMap'; bpy.ops.object.join()
    if REVIEW: P.review(ob, name)
    P.export_skinned(rig, ob, name)
    return ob


if __name__ == '__main__':
    # --only orc|knight (2026-12-22): rebuild just one, so the other's FBX stays byte for byte as it was
    ONLY = arg('--only')
    rig = P.rig_build()
    if ONLY == 'orc-old': build('SK_Orc', orc_body, orc_look, rig)
    if ONLY in (None, 'knight'):
        if ONLY is None:
            import bpy
            for o in list(bpy.data.objects):
                if o.name.startswith('SK_Orc'): bpy.data.objects.remove(o, do_unlink=True)
        build('SK_Knight', knight_body, knight_look, rig, knight_arms)
    P.OUT.mkdir(parents=True, exist_ok=True)
    old = json.loads((P.OUT / 'creatures.json').read_text()) if (P.OUT / 'creatures.json').exists() else {}
    old.update(MANIFEST)
    (P.OUT / 'creatures.json').write_text(json.dumps(old, indent=1) + '\n', encoding='utf-8')
    print('CHUCK_DESERT_CREATURES_BUILT', sorted(MANIFEST))
