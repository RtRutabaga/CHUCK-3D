"""Blender 4.5.14: Zephyros' griffons (Claude, 2026-12-06; docs/regions/ZEPHYROS-TOWER.md slice 2, the user's
specification: "griffons resting in each nest ... pets, neutral but attentive").

A D&D Large griffon: an eagle's head, neck, chest, forelegs and wings on a lion's body, hind legs and tail; about 1.9 m
from beak to rump, 2.6 m to the tail's tuft, 1.1 m at the shoulder, wings 5.6 m across spread. A cream-white head
streaked brown with a golden hooked beak and amber eyes, golden-brown neck and chest feathers, brown wings with pale
coverts and dark primaries (each flight feather a lobe of its own along the trailing edge), yellow scaled eagle legs with
dark talons, a tawny lion's coat paler under, the tail's tuft dark. Signed distance fields with the creatures' kit
(Tools/build_phleg_creatures.py, imported unchanged, as Tools/build_fey_hare.py does), on a skeleton of its own (BONES),
standing on all fours with its wings spread level (the rest pose): the game poses it in code (FeyGriffon.cpp, a poseable
mesh: lying in its nest with the wings folded, rising with them raised, beating them in flight). Nothing here is animated.

Its frame: centimetres, +X forward, +Y its left, the ground at z 0.
Colour: vertex colour RGB the albedo with its occlusion; A the sleek mask (eyes, beak, talons: glossy, no fur/feather
texture there).

blender --background --factory-startup --python Tools/build_fey_griffon.py -- [--review DIR]
  -> SourceAssets/Enemies/Feywild/Griffon/SK_FeyGriffon.fbx and griffon.json (bones, bounds, the UV scale)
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
P.OUT = ROOT / 'SourceAssets/Enemies/Feywild/Griffon'
P.REVIEW = REVIEW
import sdf_kit as K  # noqa: E402
from sdf_kit import fbm, smooth  # noqa: E402
Body, ell, V3, lin = P.Body, P.ell, P.V3, P.lin


def norm(v):
    v = np.asarray(v, float); return v / np.linalg.norm(v)


# ------------------------------------------------------------------ the skeleton (cm; +Y its left)
BONES = {
    'root':   ((0, 0, 0), (0, 0, 15), None),
    'spine':  ((-25, 0, 98), (25, 0, 104), 'root'),
    'chest':  ((25, 0, 104), (55, 0, 100), 'spine'),
    'neck':   ((55, 0, 108), (78, 0, 145), 'chest'),
    'head':   ((78, 0, 145), (112, 0, 142), 'neck'),
    'hips':   ((-25, 0, 98), (-62, 0, 94), 'spine'),
    'tail1':  ((-64, 0, 94), (-98, 0, 78), 'hips'),
    'tail2':  ((-98, 0, 78), (-130, 0, 52), 'tail1'),
    'tail3':  ((-130, 0, 52), (-158, 0, 40), 'tail2'),
}
for s, S in ((1, 'l'), (-1, 'r')):
    BONES.update({
        f'fupper_{S}': ((46, 19 * s, 88), (50, 19 * s, 52), 'chest'),
        f'flower_{S}': ((50, 19 * s, 52), (52, 19 * s, 14), f'fupper_{S}'),
        f'ffoot_{S}':  ((52, 19 * s, 14), (66, 19 * s, 2), f'flower_{S}'),
        f'thigh_{S}':  ((-50, 21 * s, 88), (-34, 21 * s, 52), 'hips'),
        f'shin_{S}':   ((-34, 21 * s, 52), (-56, 21 * s, 20), f'thigh_{S}'),
        f'hfoot_{S}':  ((-56, 21 * s, 20), (-46, 21 * s, 4), f'shin_{S}'),
        f'htoe_{S}':   ((-46, 21 * s, 4), (-32, 21 * s, 1.5), f'hfoot_{S}'),
        # the wing, spread level: arm out from the shoulder, forearm, hand to the tip
        f'wing1_{S}':  ((36, 22 * s, 118), (30, 105 * s, 128), 'chest'),
        f'wing2_{S}':  ((30, 105 * s, 128), (18, 195 * s, 124), f'wing1_{S}'),
        f'wing3_{S}':  ((18, 195 * s, 124), (-6, 282 * s, 114), f'wing2_{S}'),
    })
J = {n: (V3(*h), V3(*t)) for n, (h, t, _) in BONES.items()}
def H(b): return J[b][0]
def T(b): return J[b][1]
def along(b, t): return H(b) + (T(b) - H(b)) * t
def dirn(b): return norm(T(b) - H(b))


def build_rig():
    arm = bpy.data.armatures.new('SK_FeyGriffon_Rig')
    rig = bpy.data.objects.new('SK_FeyGriffon_Rig', arm)
    bpy.context.scene.collection.objects.link(rig)
    P.select_only(rig)
    bpy.ops.object.mode_set(mode='EDIT')
    from mathutils import Vector
    for name, (h, t, parent) in BONES.items():
        b = arm.edit_bones.new(name)
        b.head = Vector(h) * .01; b.tail = Vector(t) * .01; b.roll = 0.
    for name, (_, _, parent) in BONES.items():
        if parent: arm.edit_bones[name].parent = arm.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    return rig


def plate(z, toward):
    """A frame for a flat lobe: z along `z`, y toward `toward` (in its plane), x its thin axis."""
    z = norm(z); y = np.asarray(toward, float); y = norm(y - z * y.dot(z)); x = np.cross(y, z)
    return np.stack([x, y, z], 1)


def limb(B, bone, r0, r1, tag, k=2.5, ext0=0., ext1=0.):
    a, b = H(bone) - dirn(bone) * ext0, T(bone) + dirn(bone) * ext1
    return B.tube(bone, [a, (a + b) / 2, b], [r0, (r0 + r1) / 2 * 1.05, r1], tag, k)


EYES = {S: V3(98, 9.5 * s, 150) for s, S in ((1, 'l'), (-1, 'r'))}
EYE_R = 3.6


def griffon_body():
    B = Body(tag_reach=.7)
    # The lion's trunk, the eagle's deep keeled chest in front of it.
    B.ells('spine', [ell((0, 0, 98), (40, 25, 24))], tag='coat', k=12)
    B.ells('hips', [ell((-45, 0, 96), (26, 24, 25))], tag='coat', k=12)
    B.ells('spine', [ell((-5, 0, 80), (36, 20, 10))], tag='belly', k=10)
    B.ells('chest', [ell((40, 0, 96), (26, 23, 28)), ell((52, 0, 84), (16, 17, 18))], tag='breast', k=12)
    # The neck: a thick ruff of feathers rising to the head.
    B.tube('neck', [V3(52, 0, 104), V3(64, 0, 122), V3(80, 0, 142)], [20., 15., 11.], tag='ruff', k=8)
    B.ells('neck', [ell((60, 0, 118), (15, 17, 15))], tag='ruff', k=6)
    # The head: an eagle's, the brow heavy over the eyes, the beak deep and hooked.
    B.ells('head', [ell((92, 0, 147), (15, 11, 11)), ell((101, 0, 145), (9, 8.5, 8.5))], tag='head', k=5)
    for S, c in EYES.items():
        s = 1 if S == 'l' else -1
        B.ells('head', [ell(c + V3(1.5, -1.2 * s, 3.2), (6, 3.6, 2.2))], tag='head', k=2.)           # the brow over the eye
        B.balls('head', [c], [EYE_R], tag='eye', k=.4)
        B.ells('head', [ell((86, 8 * s, 156), (5, 2.5, 7), (-.4, .25 * s, 1.))], tag='tuft', k=1.5)  # ear tufts
    B.tube('head', [V3(104, 0, 147), V3(113, 0, 146), V3(120, 0, 141), V3(123, 0, 134)], [6.2, 5.4, 3.6, .8], tag='beak', k=2.)
    B.tube('head', [V3(104, 0, 140), V3(113, 0, 139), V3(118, 0, 137)], [4.2, 3.3, 1.4], tag='beak', k=1.5)   # the lower beak
    B.ells('head', [ell((104.5, 0, 148), (3.5, 6.5, 4))], tag='cere', k=1.5)
    # Forelegs: an eagle's, feathered at the top, then yellow scales and four talons on each foot.
    for S in 'lr':
        s = 1 if S == 'l' else -1
        limb(B, f'fupper_{S}', 11, 7.5, 'breast', ext0=5.)
        B.ells(f'fupper_{S}', [ell(along(f'fupper_{S}', .3), (12, 10, 16))], tag='breast', k=5)
        limb(B, f'flower_{S}', 4.6, 4.0, 'scale')
        limb(B, f'ffoot_{S}', 4.4, 3.2, 'scale')
        f0 = T(f'flower_{S}') + V3(0, 0, -6)
        for dx, dy in ((1, 0), (.9, .45), (.9, -.45), (-1, 0)):
            d = norm(V3(dx, dy * s, 0))
            p1 = f0 + d * 12 + V3(0, 0, -5); p2 = p1 + d * 5 + V3(0, 0, -3)
            B.tube(f'ffoot_{S}', [f0, p1], [2.4, 1.8], tag='scale', k=1.)
            B.tube(f'ffoot_{S}', [p1, p2], [1.6, .3], tag='talon', k=.4)
    # Hind legs: a lion's, great haunches, paws.
    for s, S in ((1, 'l'), (-1, 'r')):
        B.ells(f'thigh_{S}', [ell((-44, 21 * s, 80), (22, 11, 22)), ell((-36, 21 * s, 60), (13, 9, 12))], tag='coat', k=8)
        limb(B, f'shin_{S}', 7.5, 5.0, 'coat')
        limb(B, f'hfoot_{S}', 5., 4.5, 'coat', ext0=1.)
        B.ells(f'htoe_{S}', [ell(along(f'htoe_{S}', .4) + V3(0, 0, .5), (9, 7, 4))], tag='coat', k=2.)
    # The tail: a lion's, ending in a dark tuft.
    B.tube('tail1', [H('tail1'), T('tail1')], [7, 5.5], tag='coat', k=4)
    B.tube('tail2', [H('tail2'), T('tail2')], [5.5, 4.2], tag='coat', k=3)
    B.tube('tail3', [H('tail3'), T('tail3')], [4.2, 3.6], tag='coat', k=3)
    B.ells('tail3', [ell(T('tail3') + V3(-6, 0, -2), (11, 7, 7), dirn('tail3'))], tag='tuft', k=3)
    # The wings, spread: a covert-covered leading edge over each bone, flight feathers back and out from it.
    for s, S in ((1, 'l'), (-1, 'r')):
        back = V3(-1, 0, 0)
        for b, chord, thick in ((f'wing1_{S}', 58., 7.), (f'wing2_{S}', 66., 5.5), (f'wing3_{S}', 52., 4.5)):
            a = dirn(b); L = np.linalg.norm(T(b) - H(b))
            B.tube(b, [H(b), T(b)], [thick * 1.6, thick * 1.3], tag='covert', k=3)
            B.ells(b, [(along(b, .5) + back * chord * .42, np.array((thick, chord * .5, L * .56)), plate(a, back))], tag='covert', k=4)
        # the secondaries along the arm and forearm, the primaries fanning from the hand
        rows = [(f'wing1_{S}', 7, 62., 13., .0, .95), (f'wing2_{S}', 9, 70., 12., .0, 1.)]
        for b, n, Lf, Wf, t0, t1 in rows:
            for i in range(n):
                t = t0 + (t1 - t0) * (i + .5) / n
                d = norm(back * 1. + dirn(b) * (.12 + .1 * t) + V3(0, 0, -.04))
                c = along(b, t) + back * 30 + d * Lf * .5
                B.ells(b, [(c, np.array((2.2, Wf, Lf * .5)), plate(d, dirn(b)))], tag='flight', k=1.6)
        for i in range(10):
            t = (i + .5) / 10
            fan = (1 - t) * norm(V3(-1, .25 * s, 0)) + t * norm(V3(-.15, 1. * s, -.05))
            Lf = 72 + 30 * math.sin(t * math.pi * .9)
            root = along(f'wing3_{S}', .15 + .8 * t)
            c = root + fan * Lf * .5
            B.ells(f'wing3_{S}', [(c, np.array((1.8, 9.5, Lf * .5)), plate(fan, dirn(f'wing3_{S}')))], tag='primary', k=1.2)
    # Feathers and fur: soft, lumpy, more on the body than the beak and talons.
    B.disp(lambda Q: .5 * fbm(Q / 6., 2, 193) + .25 * fbm(Q / 1.6, 2, 195))
    return B


def griffon_look(body, ops, V, N):
    tags = body.tag_mask(V)
    def m(t): return tags.get(t, np.zeros(len(V)))[:, None]
    n1 = fbm(V / 8., 2, 201) * .5 + .5
    streak = fbm(V * np.array([1 / 1.2, 1 / 1.2, 1 / 5.]), 2, 203) * .5 + .5
    # lion: tawny, paler beneath
    coat = lin(176, 128, 66)[None] * (.8 + .3 * n1[:, None])
    under = smooth(-.1, -.7, N[:, 2])[:, None]
    coat = coat * (1 - under) + lin(214, 186, 140)[None] * under
    col = coat
    belly = m('belly')
    col = col * (1 - belly) + lin(206, 176, 128)[None] * belly
    # eagle: breast and ruff golden-brown with streaks, the head cream-white streaked brown
    breast = np.maximum(m('breast'), m('ruff'))
    feath = lin(150, 98, 48)[None] * (.85 + .3 * n1[:, None])
    feath = feath * (1 - .35 * smooth(.6, .8, streak)[:, None]) + lin(206, 160, 92)[None] * (.3 * smooth(.4, .2, streak)[:, None])
    col = col * (1 - breast) + feath * breast
    head = np.maximum(m('head'), m('tuft') * (V[:, 0] > 70)[:, None])
    headc = lin(232, 224, 206)[None] * (1 - .3 * smooth(.62, .82, streak)[:, None]) + lin(120, 90, 60)[None] * (.25 * smooth(.62, .82, streak)[:, None])
    col = col * (1 - head) + headc * head
    # ruff blends cream toward the head
    up = smooth(118, 140, V[:, 2])[:, None] * m('ruff')
    col = col * (1 - up) + lin(222, 206, 176)[None] * up
    # wings: coverts paler gold-brown, flight feathers brown with bars, primaries dark with pale tips
    cov = m('covert'); fl = m('flight'); pr = m('primary')
    col = col * (1 - cov) + (lin(168, 120, 64)[None] * (.85 + .3 * n1[:, None])) * cov
    bars = smooth(.45, .6, fbm(V / 3.5, 1, 207) * .5 + .5)[:, None]
    col = col * (1 - fl) + (lin(110, 74, 42)[None] * (1 - .35 * bars)) * fl
    tipd = np.zeros(len(V))
    for S in 'lr':
        tipd = np.maximum(tipd, smooth(80, 120, np.linalg.norm(V - H(f'wing3_{S}'), axis=1)))
    prc = lin(56, 40, 28)[None] * (1 - .5 * tipd[:, None]) + lin(190, 170, 140)[None] * (.5 * tipd[:, None])
    col = col * (1 - pr) + prc * pr
    # tail tuft dark (the ear tufts brown)
    tt = m('tuft') * (V[:, 0] < 0)[:, None]
    col = col * (1 - tt) + lin(60, 40, 26)[None] * tt
    et = m('tuft') * (V[:, 0] > 70)[:, None]
    col = col * (1 - et) + lin(132, 96, 60)[None] * et
    # beak and cere golden, the hook darker; scales yellow; talons dark; amber eyes with a dark pupil
    beak = m('beak'); hook = (smooth(114, 122, V[:, 0]))[:, None] * beak
    col = col * (1 - beak) + lin(222, 176, 64)[None] * beak
    col = col * (1 - hook) + lin(70, 58, 40)[None] * hook
    col = col * (1 - m('cere')) + lin(232, 190, 80)[None] * m('cere')
    col = col * (1 - m('scale')) + lin(214, 168, 70)[None] * m('scale')
    col = col * (1 - m('talon')) + lin(34, 30, 28)[None] * m('talon')
    eye = m('eye'); pupil = np.zeros(len(V))
    for S, c in EYES.items():
        s = 1 if S == 'l' else -1
        out = norm(V3(.35, s, .05))
        pupil = np.maximum(pupil, smooth(.6, .85, ((V - c) @ out) / EYE_R) * (np.linalg.norm(V - c, axis=1) < EYE_R + 1.))
    eyec = lin(214, 130, 24)[None] * (1 - pupil[:, None]) + lin(8, 6, 5)[None] * pupil[:, None]
    col = col * (1 - eye) + eyec * eye
    ao = P.sdf_ao(V, N, ops, 1.)
    col = col * (.4 + .6 * ao)[:, None]
    sleek = np.clip(eye[:, 0] + .8 * beak[:, 0] + .8 * m('talon')[:, 0] + .5 * m('cere')[:, 0], 0, 1)
    return col, sleek


def export(rig, ob):
    P.to_metres(ob)
    ob.parent = rig
    mod = ob.modifiers.new('Armature', 'ARMATURE'); mod.object = rig
    P.OUT.mkdir(parents=True, exist_ok=True)
    P.select_only(rig, ob)
    ob.select_set(True); rig.select_set(True); bpy.context.view_layer.objects.active = rig
    fbx = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False, primary_bone_axis='Y',
               secondary_bone_axis='X', use_armature_deform_only=False, mesh_smooth_type='FACE', colors_type='LINEAR')
    bpy.ops.export_scene.fbx(filepath=str(P.OUT / 'SK_FeyGriffon.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, bake_anim=False, **fbx)
    K.log('fbx', 'SK_FeyGriffon')


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = build_rig()
    body = griffon_body()
    ob, V = P.field_object('SK_FeyGriffon', body, .8, .3, griffon_look)
    W = body.weights(V)
    P.add_weights(ob, W)
    uv = round(P.unwrap(ob), 2)
    P.add_material(ob, 'Fur')
    if REVIEW:
        # Its wingspan puts the review camera beyond the default 100 m clip; the stills came out blank.
        cam = bpy.data.objects.get('Review') or bpy.data.objects.new('Review', bpy.data.cameras.new('Review'))
        cam.data.clip_end = 1e5
        P.review(ob, 'SK_FeyGriffon')
    Vz = P.verts_of(ob)
    export(rig, ob)
    info = {'uv_cm': uv, 'bones': {n: {'head': list(h), 'tail': list(t), 'parent': p} for n, (h, t, p) in BONES.items()},
            'bounds_cm': [[round(float(x), 1) for x in Vz.min(0)], [round(float(x), 1) for x in Vz.max(0)]],
            'tris': sum(len(p.vertices) - 2 for p in ob.data.polygons),
            'note': 'Tools/build_fey_griffon.py; the game poses it in code (FeyGriffon.cpp). Rest: standing, wings spread level.'}
    (P.OUT / 'griffon.json').write_text(json.dumps(info, indent=1) + '\n', encoding='utf-8')
    print('CHUCK_FEY_GRIFFON_BUILT', info['tris'], info['bounds_cm'])
