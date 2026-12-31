"""Blender 4.5.14: how the Crossroads trio carry themselves as they talk (Claude, 2026-12-30; the user: "Have more natural
body language for the centaur trios convo, don't just have the gnome point the whole time (although a left point while
saying they should go left would be a nice touch)").

blender --background --python Tools/build_fey_trio_talk.py [-- --review <dir>] [-- --take <0..2>]
  -> SourceAssets/NPCs/Fey/<Name>/Anim/AS_<Name>_Talk<0..2>.fbx, one per recording (SourceAssets/NPCs/dialogue.json,
     CrossroadsTrio), as long as the recording and 0.6 s over; SourceAssets/NPCs/Fey/talk.json

Run Tools/build_fey_trio_anims.py first: the three stand here as they do in its loop at STAND seconds. The game lays these
over that loop (FeyTrio.cpp): the horse's bones stay the loop's, all above them are these. So the centaur keeps his feet, the
satyr stays on the saddle, and the gnome goes with the satyr's chest.

  * Gestures are written as places for the wrist (in arm's lengths from the shoulder: ahead, out to his own side, up), the
    way the fingers point and the palm faces, and the fingers' curl; the arms are solved to them (two bones; half of the
    hand's twist taken by the forearm). Between gestures a hand goes home: the centaur's hang, the satyr's lie on the centaur's
    shoulders, the gnome's on his own knees.
  * TORSO leans, turns and tilts the back; HEAD is added over the look the game gives each head (toward whoever speaks);
    SHRUG lifts the shoulders.
"""
from pathlib import Path
import json
import math
import os
import sys
import bpy
from mathutils import Matrix, Quaternion, Vector

ROOT = Path(__file__).resolve().parents[1]
FEY = ROOT / 'SourceAssets/NPCs/Fey'
FPS = 30
STAND = 4.
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
REVIEW = os.path.abspath(argv[argv.index('--review') + 1]) if '--review' in argv else None
TAKES = [int(argv[argv.index('--take') + 1])] if '--take' in argv else [0, 1, 2]
LENGTHS = [16.2, 28.0, 23.1]
FBX_EXPORT = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False, primary_bone_axis='Y',
                  secondary_bone_axis='X', use_armature_deform_only=True, bake_anim=True, bake_anim_use_all_actions=False,
                  bake_anim_use_nla_strips=False, bake_anim_step=1., bake_anim_simplify_factor=0., bake_anim_force_startend_keying=True,
                  mesh_smooth_type='FACE', colors_type='LINEAR')


def V(*a): return Vector(a)
def smooth(a, b, x): t = min(1., max(0., (x - a) / (b - a))); return t * t * (3 - 2 * t)
def noise(t, k): return math.sin(t * 1.3 + k) * .5 + math.sin(t * 2.17 + k * 2.3) * .3 + math.sin(t * .61 + k * 4.1) * .6


# ------------------------------------------------------------------ the gestures
# Fingers: index, middle, ring, pinky, thumb (radians of curl).
LOOSE, OPEN, FIST = (.35, .42, .5, .58, .2), (.08, .1, .14, .2, .02), (1.2, 1.25, 1.3, 1.3, .7)
ONE, THREE, SOFT = (.03, 1.3, 1.35, 1.35, .8), (.02, .02, .04, 1.35, 1.), (.22, .28, .36, .44, .1)


def G_(p, d, n, c=SOFT, e=(-.25, .35, -1.), wave=None, at=None):
    """p the wrist (ahead, out, up; arm's lengths from the shoulder), d the fingers' way, n the palm's, c the curl, e the elbow's
    side, wave (axis, amount, Hz) a beat on it, at a place it is measured from instead of the shoulder ('satyr_head', 'brow')."""
    return dict(p=p, d=d, n=n, c=c, e=e, wave=wave, at=at)


GREET = G_((.42, .34, .16), (.12, .1, 1.), (1., .1, 0.), OPEN, wave=((0, 1, 0), .035, 1.5))
OFFER = G_((.55, .52, -.22), (.7, .7, .05), (.1, -.25, 1.), OPEN)                   # a hand opened to his side
AHEAD = G_((.72, .22, -.12), (1., .12, .12), (0., -.45, .9), OPEN)
SHRUG_ = G_((.44, .5, -.3), (.65, .75, .15), (.1, -.1, 1.), OPEN)
CALM = G_((.4, .5, .12), (.75, .5, .05), (0., 0., -1.), SOFT, wave=((0, 0, 1), .06, 2.1))   # simmer down: the palm patted down
BACK = G_((.12, .5, .22), (-.55, .35, .75), (-.2, -1., .1), SOFT)                   # a hand thrown back at those behind him
UP = G_((.2, .3, .5), (-.05, -.05, 1.), (1., -.2, 0.), ONE)
FINGER = G_((.45, .28, .16), (.12, -.05, 1.), (.5, -1., 0.), ONE)                   # a finger raised to make the point
WAG = G_((.55, .2, .1), (.45, 0., .9), (.2, -1., .1), ONE, wave=((0, 1, 0), .05, 2.8))
CHEST = G_((.36, -.22, -.3), (.05, -1., .25), (-1., 0., 0.), SOFT, e=(-.1, .8, -.7))
THROWN = G_((.42, .58, .1), (.45, .65, .6), (.35, -.2, 1.), OPEN)                   # exasperated
SIDE = G_((.42, .8, -.02), (.4, 1., -.05), (.1, 0., -1.), SOFT)                     # this way...
LEFT = G_((.12, .98, .06), (.08, 1., .03), (.1, 0., -1.), ONE, e=(-.4, .2, -1.))    # we should go LEFT
THREE_ = G_((.42, .5, .3), (.05, .1, 1.), (1., .1, 0.), THREE, e=(-.1, .7, -.8), wave=((1, 0, 0), .05, 2.2))
LOOKUP = G_((.12, .55, .5), (-.25, -.35, 1.), (.4, -1., 0.), ONE, e=(0., 1., -.3))
BELLY = G_((.36, -.05, -.62), (.15, -1., .1), (-1., 0., 0.), SOFT, e=(-.1, .9, -.4))
SHOO_IN = G_((.42, .3, .04), (.35, .1, -1.), (-1., 0., -.3), SOFT, e=(-.1, .7, -.6))
SHOO_OUT = G_((.68, .4, .06), (1., .3, .25), (-.2, 0., -1.), OPEN, e=(-.1, .7, -.6))
PAT = G_((-.06, -.02, .1), (1., -.1, -.25), (.1, 0., -1.), SOFT, e=(-.2, .8, -.3), wave=((0, 0, 1), .05, 2.3), at='satyr_head')
BROW = G_((.16, .08, -.13), (-.1, -.35, 1.), (-1., 0., 0.), LOOSE, e=(.1, .6, -1.), at='brow')
WEIGH = lambda up: G_((.5, .5, -.12 + up), (.8, .6, .05), (0., -.15, 1.), OPEN)
HOME = None

# Per recording and speaker: arms 'l'/'r' [(there, held till, gesture)], torso [(there, till, (lean, turn to his left, tilt to
# his right) deg)], head the same (added), shrug [(there, till, deg)], and beats: (kind, from, to, deg, Hz) on the head.
C_, S_, G__ = 'FeyCentaur', 'FeySatyr', 'FeyGnome'
TALK = [
    {   # Well met, traveler!
        C_: dict(r=[(.45, 1.5, GREET), (2.2, 3.3, AHEAD)], l=[(10.3, 12.3, CALM)],
                 torso=[(.7, 1.3, (9, 0, 0)), (2.3, 3.3, (2, -6, 0)), (4.0, 8.2, (0, 5, 0)), (10.2, 12.4, (-3, 24, -3)), (13.2, 15.2, (2, 0, 0))],
                 head=[(.7, 1.2, (8, 0, 0)), (12.9, 15.4, (7, 0, 4))], shrug=[(13.0, 13.6, 7)], beats=[('shake', 13.4, 15.2, 5, .9)]),
        S_: dict(r=[(5.9, 6.4, FINGER), (7.0, 8.5, THREE_)], l=[(5.6, 8.2, OFFER)],
                 torso=[(5.5, 6.6, (-3, -8, 0)), (7.1, 8.5, (-7, 6, 3)), (9.0, 10.2, (4, 0, 0)), (12.0, 14.0, (2, -4, -3))],
                 head=[(7.1, 8.5, (-7, 0, 5))], shrug=[(9.9, 11.5, 6)], beats=[('laugh', 8.0, 9.8, 5, 4.2), ('laugh', 14.7, 16., 4, 4.)]),
        G__: dict(r=[(3.6, 4.7, AHEAD), (9.0, 9.7, THROWN), (12.7, 14.4, WAG)], l=[(3.75, 4.6, CHEST), (9.05, 9.6, THROWN)],
                  torso=[(3.5, 4.8, (10, 0, 0)), (6.6, 8.2, (-4, 0, 0)), (9.0, 9.7, (-9, 0, 0)), (12.6, 14.4, (6, 0, 7)), (14.8, 15.5, (17, 0, 0))],
                  head=[(9.0, 9.7, (-8, 0, 0)), (14.8, 15.5, (-6, 0, 0))], shrug=[(9.0, 9.6, 10), (12.6, 14.2, 7)],
                  beats=[('shake', 7.4, 8.8, 7, 1.6), ('wobble', 12.4, 14.5, 7, 2.2)]),
    },
    {   # Shall we go right or left?
        C_: dict(r=[(1.35, 1.95, OFFER), (12.7, 14.3, UP), (24.6, 25.6, HOME)], l=[(2.1, 2.9, OFFER)],
                 torso=[(1.3, 1.8, (0, -9, 0)), (2.1, 2.8, (0, 10, 0)), (12.6, 14.3, (-2, -14, 2)), (17.7, 19.6, (0, 13, 0)), (20.9, 23.5, (1, 0, 0))],
                 head=[(12.8, 14.2, (-6, 0, 0)), (24.5, 27.4, (4, 0, 4))], beats=[('nod', 6.8, 8.0, 4, 1.4), ('shake', 12.3, 13.1, 8, 1.6)]),
        S_: dict(r=[(3.5, 4.6, SIDE), (10.6, 12.2, LOOKUP), (19.6, 20.8, SHRUG_)], l=[(3.7, 4.6, SHRUG_), (19.65, 20.8, SHRUG_), (25.0, 27.3, BELLY)],
                 torso=[(3.4, 4.7, (2, -10, 0)), (10.5, 12.3, (-8, -5, 3)), (19.5, 20.8, (-3, 0, 5)), (24.6, 27.4, (-9, 9, -4))],
                 head=[(10.5, 12.2, (-10, 0, 0)), (19.5, 20.8, (0, 0, 10)), (24.6, 27.6, (-13, 0, -7))], shrug=[(3.7, 4.5, 8), (19.6, 20.7, 13)],
                 beats=[('nod', 13.0, 14.2, 5, 1.7), ('shake', 19.4, 20.7, 6, 1.3)]),
        G__: dict(r=[(5.2, 6.5, THROWN), (7.6, 8.35, SIDE), (15.0, 16.4, FINGER), (21.3, 23.6, PAT)],
                  l=[(5.25, 6.4, THROWN), (9.1, 9.85, SIDE), (17.75, 20.1, LEFT)],
                  torso=[(5.2, 6.5, (8, 0, 0)), (7.6, 8.4, (2, -14, 5)), (9.1, 9.9, (2, 14, -5)), (14.9, 16.9, (-7, 0, 0)), (17.7, 19.9, (3, 17, -5)), (21.2, 23.7, (13, 0, 0)), (25.0, 27.6, (22, -6, 6))],
                  head=[(5.2, 6.4, (-6, 0, 0)), (15.0, 16.9, (-8, 0, 0)), (17.7, 19.9, (0, 20, 0)), (25.0, 27.8, (12, 0, 5))], shrug=[(5.3, 6.3, 9)],
                  beats=[('shake', 3.6, 5.0, 6, 1.6), ('shake', 10.6, 12.2, 4, 1.4), ('nod', 17.3, 19.0, 6, 1.7), ('nod', 21.4, 23.4, 4, 1.4)]),
    },
    {   # I feel like I'm carrying this whole group
        C_: dict(r=[(1.7, 2.3, CHEST), (2.7, 4.0, BACK), (12.2, 13.6, OFFER)], l=[(2.75, 3.9, OFFER)],
                 torso=[(.5, 1.4, (5, 0, 0)), (2.7, 4.0, (-4, -15, 3)), (4.8, 7.8, (6, 0, 0)), (12.2, 13.6, (0, -5, 0)), (16.9, 19.3, (0, 5, 0)), (20.0, 22.4, (6, 0, 0))],
                 head=[(.6, 1.4, (8, 0, 5)), (5.0, 7.8, (9, 0, 0)), (20.0, 22.6, (10, 0, 3))], shrug=[(2.8, 3.6, 9), (20.0, 20.7, 8)],
                 beats=[('shake', 5.2, 7.6, 5, .8), ('shake', 20.6, 22.4, 5, .8)]),
        S_: dict(r=[(5.0, 7.8, BELLY), (10.6, 11.8, SHRUG_), (12.3, 12.9, WEIGH(.12)), (13.1, 13.7, WEIGH(-.08)), (17.6, 18.2, SIDE), (18.7, 19.5, SHRUG_)],
                 l=[(10.65, 11.8, SHRUG_), (12.3, 12.9, WEIGH(-.08)), (13.1, 13.7, WEIGH(.12)), (17.4, 18.1, OFFER), (18.5, 19.5, SIDE)],
                 torso=[(4.6, 5.8, (-9, 0, 0)), (6.2, 7.8, (8, 0, 3)), (10.5, 11.8, (3, 0, 0)), (12.3, 12.9, (0, -6, 0)), (13.1, 13.7, (0, 6, 0)), (17.0, 18.1, (0, -9, 4)), (18.5, 19.4, (0, 9, -4))],
                 head=[(4.6, 5.8, (-14, 0, 0)), (6.2, 7.8, (6, 0, 0)), (16.9, 17.6, (0, 0, 10)), (18.0, 19.5, (0, 0, -9))], shrug=[(10.7, 11.7, 11), (18.7, 19.4, 9)],
                 beats=[('laugh', 4.4, 8.0, 8, 4.4)]),
        G__: dict(r=[(8.5, 9.9, WAG), (14.7, 14.9, SHOO_IN), (15.15, 15.3, SHOO_OUT), (15.6, 15.7, SHOO_IN), (16.0, 16.5, SHOO_OUT), (20.0, 22.6, BROW)], l=[(8.6, 9.6, THROWN)],
                  torso=[(4.8, 8.0, (-6, 0, 0)), (8.4, 9.9, (15, 0, 0)), (10.8, 13.4, (-4, 0, 0)), (14.5, 16.6, (6, -9, 0)), (19.9, 22.7, (15, 0, 0))],
                  head=[(8.4, 9.9, (-7, 0, 0)), (20.0, 22.7, (17, 0, 0))], shrug=[(4.9, 7.6, 6), (8.5, 9.4, 9), (20.0, 20.6, 8)],
                  beats=[('shake', 5.2, 7.4, 6, 1.3), ('shake', 11.4, 13.4, 5, 1.1), ('nod', 14.7, 16.4, 6, 1.9), ('shake', 20.4, 22.6, 5, .9)]),
    },
]

# ------------------------------------------------------------------ the three, as they stand
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene; scene.render.fps = FPS
RIG = {}
for name in (C_, S_, G__):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(FEY / f'{name}/Anim/AS_{name}_Mill.fbx'), automatic_bone_orientation=False, ignore_leaf_bones=False)
    new = [o for o in bpy.data.objects if o not in before]
    rig = next(o for o in new if o.type == 'ARMATURE'); rig.name = f'Rig_{name}'
    RIG[name] = (rig, [o for o in new if o.type == 'MESH'])
scene.render.fps = FPS; scene.render.fps_base = 1.
acts = {n: RIG[n][0].animation_data.action.frame_range[:] for n in RIG}
print('CHUCK_TRIO_TALK_LOADED', {n: [round(x) for x in r] for n, r in acts.items()})
f0 = acts[C_][0]; scene.frame_set(int(round(f0 + STAND * FPS))); bpy.context.view_layer.update()


class Body:
    """One rig's pose as plain arithmetic: basis per bone, everything else from the rest."""
    def __init__(self, name):
        self.name = name; self.rig, self.meshes = RIG[name]; self.W = self.rig.matrix_world.copy()
        B = self.rig.data.bones
        self.order = [b.name for b in B]   # parents first
        self.parent = {b.name: b.parent.name if b.parent else None for b in B}
        self.rest = {b.name: b.matrix_local.copy() for b in B}
        self.local = {b.name: (b.parent.matrix_local.inverted() @ b.matrix_local) if b.parent else b.matrix_local.copy() for b in B}
        self.base = {b: self.rig.pose.bones[b].matrix_basis.copy() for b in self.order}
        self.scale = self.W.to_scale().x
        self.basis = dict(self.base); self.solve(); self.M0 = dict(self.M); self.moved = set()

    def solve(self, only=None):
        if only is None: self.M = {}
        for b in (self.order if only is None else only):
            p = self.parent[b]; self.M[b] = (self.M[p] @ self.local[b] if p else self.local[b]) @ self.basis[b]

    def at(self, b, M=None): return self.W @ (M or self.M)[b].translation
    def rot(self, b, M=None): return (self.W @ (M or self.M)[b]).to_quaternion()

    def turn(self, b, q):
        """Bone b turned by q (world, as he stands facing +X), over how he stands."""
        r = (self.W @ self.M0[b]).to_quaternion()
        self.basis[b] = self.base[b] @ (r.inverted() @ q @ r).to_matrix().to_4x4(); self.moved.add(b)

    def face(self, b, q):
        """Bone b's rotation in the world set to q (its parent solved)."""
        p = self.parent[b]; up = (self.W @ self.M[p] @ self.local[b]).to_quaternion()
        t = self.base[b].translation
        self.basis[b] = Matrix.Translation(t) @ (up.inverted() @ q).to_matrix().to_4x4(); self.moved.add(b); self.solve([b])


BODY = {n: Body(n) for n in RIG}
C, S, G = (BODY[n] for n in (C_, S_, G__))
FINGERS = ('index', 'middle', 'ring', 'pinky', 'thumb')
for b in (C, S, G):
    b.arm = {}
    for sd in 'lr':
        ua, la, ha = f'upperarm_{sd}', f'lowerarm_{sd}', f'hand_{sd}'
        L1 = (b.at(la, b.rest) - b.at(ua, b.rest)).length; L2 = (b.at(ha, b.rest) - b.at(la, b.rest)).length
        hr = (b.W @ b.rest[ha]).to_quaternion(); fr = (b.W @ b.rest[f'middle_01_{sd}']).to_quaternion()
        fy = hr.inverted() @ (b.at(f'middle_01_{sd}', b.rest) - b.at(ha, b.rest)).normalized()
        palm = hr.inverted() @ (fr @ V(0, 0, 1)); palm = (palm - fy * palm.dot(fy)).normalized()   # (curled about X, a fingertip goes toward Z: the palm's side)
        b.arm[sd] = dict(L1=L1, L2=L2, fy=fy, palm=palm, tips=[f for f in FINGERS if f'{f}_02_{sd}' in b.rest])
    print('CHUCK_TRIO_TALK_ARM', b.name, 'length_cm', round((b.arm['l']['L1'] + b.arm['l']['L2']) * 100, 1), 'scale', round(b.scale, 4), 'extra', [x for x in b.order if 'twist' in x][:4])


def track(keys, t, ease=.55):
    """Where a track of (there, till, value) stands at t: the two values between and how far from one to the other."""
    prev, out = None, .0
    for k in keys:
        a, b, v = k
        if t < a:
            start = a - ease if prev is None or prev[1] < a - 2 * ease else max(prev[1], a - ease)
            if prev is not None and prev[1] < a - 2 * ease:    # home between them
                if t < prev[1] + ease * 1.25: return prev[2], None, smooth(prev[1], prev[1] + ease * 1.25, t)
                return None, v, smooth(start, a, t)
            return (prev[2] if prev else None), v, smooth(start, a, t)
        if t <= b: return v, v, 0.
        prev = k
    if prev is None: return None, None, 0.
    return prev[2], None, smooth(prev[1], prev[1] + ease * 1.25, t)


def number(keys, t, ease=.6):
    a, b, u = track(keys, t, ease); z = (0., 0., 0.); a = a or z; b = b or z
    return [x + (y - x) * u for x, y in zip(a, b)]


def scalar(keys, t): return number([(a, b, (v, 0, 0)) for a, b, v in keys], t, .35)[0]


def beats(spec, t):
    """The head's beats: a shake, a nod, a wobble of mockery, a laugh (which also shakes the shoulders)."""
    p = y = r = laugh = 0.
    for kind, a, b, amp, hz in spec:
        k = smooth(a, a + .3, t) * (1. - smooth(b - .35, b, t)); s = math.sin(2 * math.pi * hz * (t - a))
        if kind == 'shake': y += k * amp * s
        elif kind == 'nod': p += k * amp * (.5 - .5 * math.cos(2 * math.pi * hz * (t - a)))
        elif kind == 'wobble': r += k * amp * s; y += k * amp * .4 * math.sin(math.pi * hz * (t - a))
        elif kind == 'laugh': laugh += k * amp * (.6 + .4 * math.sin(t * 2.3)) * s; p -= k * amp * .8
    return p, y, r, laugh


def euler(lean, turn, tilt):
    return Quaternion(V(0, 0, 1), math.radians(turn)) @ Quaternion(V(0, 1, 0), math.radians(lean)) @ Quaternion(V(1, 0, 0), math.radians(tilt))


def solve_arm(b, sd, wrist, elbow_to, hand_q, curl):
    A = b.arm[sd]; ua, la, ha = f'upperarm_{sd}', f'lowerarm_{sd}', f'hand_{sd}'
    sh = b.at(ua); d = wrist - sh; far = (A['L1'] + A['L2']) * .985; near = abs(A['L1'] - A['L2']) + .02
    n = d.length; d.normalize(); n = min(far, max(near, n))
    x = (A['L1'] ** 2 - A['L2'] ** 2 + n * n) / (2 * n); h = math.sqrt(max(0., A['L1'] ** 2 - x * x))
    side = elbow_to - sh; side = side - d * side.dot(d)
    side = side.normalized() if side.length > 1e-4 else V(0, 0, -1)
    el = sh + d * x + side * h; wr = sh + d * n
    for bone, a, z, child in ((ua, sh, el, la), (la, el, wr, ha)):
        b.basis[bone] = b.base[bone].copy(); b.solve([bone]); q = b.rot(bone)
        now = q @ ((b.W @ b.M[bone]).to_quaternion().inverted() @ ((b.W @ b.M[bone] @ b.local[child]).translation - b.at(bone))).normalized()
        q = now.rotation_difference((z - a).normalized()) @ q
        b.face(bone, q)
        if bone == la:   # half of the hand's twist against the forearm goes into the forearm
            fore = (z - a).normalized(); rest_h = b.rot(la) @ b.local[ha].to_quaternion() @ b.base[ha].to_quaternion()
            rel = hand_q @ rest_h.inverted(); proj = V(rel.x, rel.y, rel.z).dot(fore)
            tw = 2 * math.atan2(proj, rel.w); tw = (tw + math.pi) % (2 * math.pi) - math.pi
            b.face(la, Quaternion(fore, max(-1.3, min(1.3, tw * .5))) @ b.rot(la))
    b.face(ha, hand_q)
    for i, f in enumerate(FINGERS):
        for j, k in ((1, .75), (2, 1.), (3, .8)):
            bone = f'{f}_0{j}_{sd}'
            if bone not in b.rest or (f == 'thumb' and j == 1): continue
            b.basis[bone] = Quaternion(V(1, 0, 0), curl[i] * (1. if f == 'thumb' else k)).to_matrix().to_4x4(); b.moved.add(bone)
    return el, (wr - wrist).length


def hand_q(b, sd, d, n):
    A = b.arm[sd]; d = d.normalized(); n = (n - d * n.dot(d)).normalized()
    want = Matrix((d, n, d.cross(n))).transposed(); have = Matrix((A['fy'], A['palm'], A['fy'].cross(A['palm']))).transposed()
    return (want @ have.transposed()).to_quaternion()


def home(b, sd):
    """Where a hand rests now: (wrist, elbow, hand's rotation, curl), carried by what it rests on."""
    ha, la = f'hand_{sd}', f'lowerarm_{sd}'
    if b is G:
        sgn = 1. if sd == 'l' else -1.
        knee, hip = b.at(f'calf_{sd}'), b.at(f'thigh_{sd}'); L = b.arm[sd]['L1'] + b.arm[sd]['L2']
        q = b.rot('spine_03') @ b.rot('spine_03', b.M0).inverted()
        wr = hip.lerp(knee, .55) + V(-.02, .02 * sgn, .075 * L / .45)
        return wr, b.at(f'upperarm_{sd}') + V(-.15, .35 * sgn, -.3), hand_q(b, sd, V(.85, -.15 * sgn, -.45), V(0, 0, -1)), (.5, .55, .6, .65, .2)
    on = C if b is S else b
    D = (on.W @ on.M['spine_03']) @ (on.W @ on.M0['spine_03']).inverted()
    if b is S: wr, el, q = D @ b.at(ha, b.M0), D @ b.at(la, b.M0), D.to_quaternion() @ b.rot(ha, b.M0)
    else: wr, el, q = D @ b.at(ha, b.M0), D @ b.at(la, b.M0), D.to_quaternion() @ b.rot(ha, b.M0)
    return wr, el, q, (.55, .55, .55, .55, .25) if b is S else (.7, .75, .8, .85, .35)


def gesture(b, sd, g, t):
    sgn = 1. if sd == 'l' else -1.; L = b.arm[sd]['L1'] + b.arm[sd]['L2']
    turn = b.rot('spine_03') @ b.rot('spine_03', b.M0).inverted(); turn = Quaternion().slerp(turn, .8)   # (his arms go with his back, not quite wholly)
    vec = lambda v: turn @ V(v[0], v[1] * sgn, v[2])
    o = b.at(f'upperarm_{sd}'); p = V(*g['p'])
    if g['wave']: ax, amp, hz = g['wave']; p = p + V(*ax) * amp * math.sin(2 * math.pi * hz * t)
    if g['at'] == 'satyr_head':
        o = S.at('head').lerp((S.W @ S.M['head'] @ Matrix.Translation(V(0, S.rig.data.bones['head'].length, 0))).translation, .95)
    elif g['at'] == 'brow':
        o = b.at('brow_l').lerp(b.at('brow_r'), .5) if 'brow_l' in b.rest else b.at('head') + V(.08, 0, .1)
    wr = o + (vec(p) * L if not g['at'] else V(p.x, p.y * sgn, p.z))
    return wr, b.at(f'upperarm_{sd}') + vec(g['e']) * L, hand_q(b, sd, vec(g['d']), vec(g['n'])), g['c']


def pose(b, spec, t, k):
    lean, turn, tilt = number(spec.get('torso', []), t); hp, hy, hr = number(spec.get('head', []), t)
    bp, by, br, laugh = beats(spec.get('beats', []), t); up = scalar(spec.get('shrug', []), t) + abs(laugh) * .5
    breath = math.sin(2 * math.pi * t / 3.6 + k)
    lean += .9 * breath + 1.1 * noise(t * .7, k) + laugh * .45; turn += 1.6 * noise(t * .5, k + 2); tilt += 1. * noise(t * .43, k + 5)
    for i, bone in enumerate(('spine_01', 'spine_02', 'spine_03')): b.turn(bone, euler(lean / 3, turn / 3, tilt / 3))
    for sd, sgn in (('l', 1.), ('r', -1.)): b.turn(f'clavicle_{sd}', Quaternion(V(1, 0, 0), math.radians((up + .7 * breath) * sgn)))
    b.turn('neck_01', Quaternion()); b.turn('head', euler(hp + bp + 1.2 * noise(t * .8, k + 7), hy + by + 1.5 * noise(t * .6, k + 9), hr + br))


CARRY = (S.W @ S.M0['spine_03']).inverted() @ (G.W @ G.M0['Root'])
def frame(take, t):
    miss = (0., '')
    for k, b in enumerate((C, S, G)):
        spec = TALK[take][b.name]; b.basis = dict(b.base); pose(b, spec, t, k * 2.7)
        if b is G:   # carried by the satyr's chest
            b.basis['Root'] = b.local['Root'].inverted() @ (b.W.inverted() @ S.W @ S.M['spine_03'] @ CARRY); b.moved.add('Root')
        b.solve()
        for sd in 'lr':
            a, z, u = track(spec.get(sd, []), t); h = home(b, sd)
            A = gesture(b, sd, a, t) if a else h; Z = gesture(b, sd, z, t) if z else h
            wr = A[0].lerp(Z[0], u)
            if a is not z: wr = wr + V(.05, 0, .03) * math.sin(math.pi * u)   # (round, not straight through what lies between)
            q2 = Z[2] if A[2].dot(Z[2]) >= 0 else -Z[2]
            el, m = solve_arm(b, sd, wr, A[1].lerp(Z[1], u), A[2].slerp(q2, u), [x + (y - x) * u for x, y in zip(A[3], Z[3])])
            if u in (0., 1.): miss = max(miss, (m, f'{b.name}_{sd}'))
        b.solve()
    return miss


def show():
    for b in (C, S, G):
        for bone in b.order: b.rig.pose.bones[bone].matrix_basis = b.basis[bone]


for b in (C, S, G):
    b.rig.animation_data.action = None
    for pb in b.rig.pose.bones: pb.rotation_mode = 'QUATERNION'
meta = {'fps': FPS, 'takes': []}
for take in TAKES:
    n = int(LENGTHS[take] * FPS); worst = ((0., ''), 0.); keys = {}
    for f in range(n + 1):
        m = frame(take, f / FPS); worst = max(worst, (m, f / FPS))
        for b in (C, S, G):
            for bone in (b.order if f in (0, n) else b.moved):
                loc, q, _ = b.basis[bone].decompose(); keys.setdefault((b.name, bone), []).append((f, loc.copy(), q.copy()))
    for b in (C, S, G):
        act = bpy.data.actions.new(f'{b.name}_Talk{take}'); b.rig.animation_data.action = act
        for bone in b.order:
            ks = keys[(b.name, bone)]; pb = b.rig.pose.bones[bone]; last = None
            for f, loc, q in ks:
                if last is not None and last.dot(q) < 0: q.negate()
                last = q; pb.rotation_quaternion = q; pb.location = loc
                pb.keyframe_insert('rotation_quaternion', frame=f)
                if bone == 'Root' or f in (0, n): pb.keyframe_insert('location', frame=f)
    scene.frame_start, scene.frame_end = 0, n
    print('CHUCK_TRIO_TALK', take, 'frames', n + 1, 'out_of_reach_cm', round(worst[0][0] * 100, 1), worst[0][1], 'at', round(worst[1], 2))
    meta['takes'].append({'take': take, 'seconds': LENGTHS[take]})
    if REVIEW:
        s = scene; s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.light = 'STUDIO'; s.display.shading.color_type = 'MATERIAL'; s.display.shading.show_cavity = True
        for m in bpy.data.materials:
            nm = m.name
            m.diffuse_color = ((.62, .44, .34, 1) if nm.startswith('Skin') else (.45, .25, .12, 1) if 'coat' in nm else (.35, .05, .4, 1) if 'blanket' in nm else (.05, .2, .05, 1) if 'felt' in nm
                               else (.08, .06, .05, 1) if nm.startswith(('HorseHair', 'GoatFur')) else (.6, .55, .45, 1) if 'horn' in nm else (.3, .25, .2, 1))
        if not s.camera:
            cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); s.collection.objects.link(cam); s.camera = cam; cam.data.lens = 45
            s.render.resolution_x, s.render.resolution_y = 640, 640
        times = sorted({round((a + z) / 2, 2) for who in TALK[take].values() for sd in 'lr' for a, z, g in who.get(sd, []) if g})
        for t in times:
            s.frame_set(int(t * FPS)); look = V(.05, 0, 2.05); s.camera.location = look + V(3.6, -1.5, .15)
            s.camera.rotation_euler = (look - s.camera.location).to_track_quat('-Z', 'Y').to_euler()
            s.render.filepath = os.path.join(REVIEW, f'talk{take}_{t:05.2f}.png'); bpy.ops.render.render(write_still=True)
    if '--no-export' in argv: continue
    for b in (C, S, G):
        others = [x for x in (C, S, G) if x is not b]
        for i, r in enumerate(others): r.rig.name = f'Other{i}'
        b.rig.name = 'HumanRig'; out = FEY / b.name / 'Anim'
        bpy.ops.object.select_all(action='DESELECT'); b.rig.select_set(True)
        min(b.meshes, key=lambda o: len(o.data.vertices)).select_set(True)   # (the clip needs only the bones: one small piece keeps the file a skinned one)
        bpy.context.view_layer.objects.active = b.rig
        bpy.ops.export_scene.fbx(filepath=str(out / f'AS_{b.name}_Talk{take}.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, **FBX_EXPORT)
        for x in (C, S, G): x.rig.name = f'Rig_{x.name}'
if len(TAKES) == 3 and '--no-export' not in argv: (FEY / 'talk.json').write_text(json.dumps(meta, indent=1) + '\n', encoding='utf-8')
print('CHUCK_TRIO_TALK_DONE')
