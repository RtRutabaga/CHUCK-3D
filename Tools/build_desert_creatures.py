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


if __name__ == '__main__':
    rig = P.rig_build()
    body = orc_body()
    ob, V = P.field_object('SK_Orc', body, .55, .3, orc_look)
    P.add_weights(ob, body.weights(V))
    MANIFEST['SK_Orc'] = {'uv_cm': round(P.unwrap(ob), 2)}
    P.add_material(ob, 'Skin')
    if REVIEW: P.review(ob, 'SK_Orc')
    P.export_skinned(rig, ob, 'SK_Orc')
    P.OUT.mkdir(parents=True, exist_ok=True)
    old = json.loads((P.OUT / 'creatures.json').read_text()) if (P.OUT / 'creatures.json').exists() else {}
    old.update(MANIFEST)
    (P.OUT / 'creatures.json').write_text(json.dumps(old, indent=1) + '\n', encoding='utf-8')
    print('CHUCK_DESERT_CREATURES_BUILT', sorted(MANIFEST))
