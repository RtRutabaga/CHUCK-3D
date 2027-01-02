"""Blender 4.5.14 + MPFB 2.0.17: build the human NPCs from SourceAssets/NPCs/humans.json
(user 2026-09-30: NPCs at about Blade & Sorcery: Nomad quality, copied with minor changes).

blender --background --python Tools/build_npc_humans.py [-- Name ...] [--review dir]
  -> SourceAssets/NPCs/Humans/<Name>/SK_<Name>.fbx, SourceAssets/NPCs/Humans/manifest.json,
     SourceAssets/NPCs/Humans/Textures/* (the MakeHuman textures used, CC0)

Each NPC is data: MakeHuman macro sliders, skin, eyes, brows, lashes, hair and an
outfit from the clothing kit below. MPFB builds the body (CC0 MakeHuman base mesh
and targets) with MPFB's game engine rig ("game_engine": Unreal mannequin bone
names, three bones per finger; CMU motion capture is mapped onto it by name in
build_npc_mocap.py. It replaced "cmu_mb", whose one finger bone per hand made
stiff paddle hands), and fits the eyes, brows,
lashes and hair. Clothing is made from the body's own surface for each region,
pushed out and thickened into cloth with clean hems, so it fits, carries the
body's skin weights and bends with it; body faces fully under cloth are removed
so nothing pokes through. Fabric UVs are a box projection at a fixed real-world
scale (the fabric's real size per texture repeat), so a weave reads true on
every garment. The fabric texture supplies weave and grain only: the material
greys it and multiplies by `gain` (1 / its mean linear luminance, measured
here) and the NPC's tint, so tint is the cloth's actual colour. Output faces +X, centimetres via FBX unit conversion (metres in Blender).
"""
from pathlib import Path
import json
import math
import shutil
import sys
import bmesh
import bpy
from mathutils import Matrix, Vector, kdtree
from mathutils.bvhtree import BVHTree
from bl_ext.user_default.mpfb.services import HumanService, TargetService, LocationService
import importlib.util as _ilu
import types as _types
_ss = _ilu.spec_from_file_location('npc_strands', Path(__file__).resolve().parent / 'npc_strands.py')
STRANDS = _ilu.module_from_spec(_ss); _ss.loader.exec_module(STRANDS)   # strand grooms (spec `groom`)

ROOT = Path(__file__).resolve().parents[1]
DATA = Path(LocationService.get_user_data())
SPEC = json.loads((ROOT / 'SourceAssets/NPCs/humans.json').read_text(encoding='utf-8'))['npcs']
OUT = ROOT / 'SourceAssets/NPCs/Humans'
LIP_SPLIT = ROOT / 'SourceAssets/NPCs/lip_split.json'
TEX = OUT / 'Textures'
CLOTH = ROOT / 'SourceAssets/Surfaces/Cloth'
ARMOR = ROOT / 'SourceAssets/Surfaces/Armor'   # generated mail (Tools/build_dwarf_textures.py); an outfit item names it with `folder`
HEROES = ROOT / 'SourceAssets/Surfaces/Heroes'   # the temple heroes' surfaces (velvet, suede, leather, metals); also by `folder`
# Real-world size of one repeat of each fabric (Poly Haven's dimensions; the mail's own).
TILE_CM = {r['asset']: r['size_cm'] for d in (HEROES, CLOTH, ARMOR) if (d / 'manifest.json').exists()
           for r in json.loads((d / 'manifest.json').read_text(encoding='utf-8'))['assets']}
FBX = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False, primary_bone_axis='Y',
           secondary_bone_axis='X', use_armature_deform_only=True, mesh_smooth_type='FACE', bake_anim=False,
           colors_type='LINEAR')   # vertex colour is data (the scalp's stubble density), not a colour to gamma-encode
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
REVIEW = argv[argv.index('--review') + 1] if '--review' in argv else None
ONLY = [a for a in argv if a in SPEC]


def reset_scene():
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
    for block in (bpy.data.meshes, bpy.data.armatures, bpy.data.materials, bpy.data.images):
        for item in list(block):
            if item.users == 0: block.remove(item)
    s = bpy.context.scene
    s.unit_settings.system = 'METRIC'; s.unit_settings.scale_length = 1.


def activate(obj):
    bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active = obj


def apply_modifier(obj, kind):
    activate(obj)
    for m in list(obj.modifiers):
        if m.type == kind: bpy.ops.object.modifier_apply(modifier=m.name)


# ------------------------------------------------------------ body regions
def dominant_bones(obj, rig):
    names = {b.name for b in rig.data.bones}
    index = {g.index: g.name for g in obj.vertex_groups if g.name in names}
    out = []
    for v in obj.data.vertices:
        best, w = None, 0.
        for g in v.groups:
            if g.group in index and g.weight > w: best, w = index[g.group], g.weight
        out.append(best)
    return out


class Body:
    """Joint heights and a classifier for each vertex (metres, Blender: front -Y)."""
    def __init__(self, obj, rig, eye_z):
        self.obj, self.rig = obj, rig
        self.bone = dominant_bones(obj, rig)
        self.co = [obj.matrix_world @ v.co for v in obj.data.vertices]
        J = lambda b, tail=False: rig.matrix_world @ (rig.data.bones[b].tail_local if tail else rig.data.bones[b].head_local)
        self.elbow, self.wrist = J('lowerarm_l'), J('hand_l')
        self.knee, self.ankle = J('calf_l'), J('foot_l')
        self.hips, self.neck, self.head = J('pelvis'), J('neck_01'), J('head')
        self.shoulder = J('upperarm_l')
        self.waist_z = self.hips.z + .085
        zs = [c.z for c in self.co]
        self.top, self.floor = max(zs), min(zs)
        self.brow_z = eye_z + .028
        self.eye_z = eye_z

    # MPFB's game_engine rig (Unreal mannequin names, three bones per finger).
    ARMS = {'clavicle_l', 'upperarm_l', 'clavicle_r', 'upperarm_r'}
    FOREARMS = {'lowerarm_l', 'lowerarm_r'}
    TORSO = {'spine_01', 'spine_02', 'spine_03', 'pelvis'}
    LEGS = {'thigh_l', 'thigh_r', 'calf_l', 'calf_r'}
    FEET = {'foot_l', 'foot_r', 'ball_l', 'ball_r'}
    NECK, HEAD = 'neck_01', 'head'

    def forearm_u(self, c):
        """0 at the elbow, 1 at the wrist (by height)."""
        return (self.elbow.z - c.z) / max(1e-4, self.elbow.z - self.wrist.z)

    def boot_top(self, opts=None):
        """Top of a boot: `height` above the ankle (default a calf boot; a shoe is ~.06)."""
        return self.ankle.z + (opts or {}).get('height', .17)

    def strap_heights(self, opts):
        """A bootstrap item's straps: `at` fractions from the boot's ankle cut (0) to its top (1); `boots` its boots."""
        lo, hi = self.ankle.z + .045, self.boot_top(opts['boots_opts'])
        return [lo + f * (hi - lo) for f in opts.get('at', (.1, .45, .8))]

    def margin(self, i, piece, opts):
        """edge_margin, torn if the garment is `ragged` (the sewer zombie's rags)."""
        m = self.edge_margin(i, piece, opts)
        if opts.get('ragged') and m > -1.:
            m = min(m - tatter_hem(self.co[i], opts['ragged']), tatter_holes(self.co[i], opts['ragged']))
        return m

    def edge_margin(self, i, piece, opts):
        """Signed distance (metres, + inside) from vertex i to the edge of a
        garment. Cloth is cut exactly where this crosses zero, so hems follow
        a clean line rather than the body's quads; -1 means "never this
        garment" (wrong part of the body)."""
        b, c = self.bone[i], self.co[i]
        OUT = -1.
        clamp = lambda x: min(1., max(0., x))
        # Cut from the skirt helper surface (see skirt_source), not the body:
        if piece == 'skirt':
            return c.z - (self.floor + opts.get('hem', .07))   # (`hem`: metres above the floor; the lady in red's dress, 2026-12-13)
        if piece == 'apron':   # a front panel over the skirt (the smith's: longer `bottom`, wider `width`)
            return min(c.z - (self.floor + opts.get('bottom', .3)), opts.get('width', .15) - abs(c.x), -c.y - .01)
        if piece == 'coatskirt':
            # A frock coat's skirts (the pirate captain, 2026-11-02): from under the belt (`top` below the waist)
            # to the `hem` (a fraction of the waist's height above the floor: .5 about the knee), open at the
            # front and wider toward the hem (`open`, `spread`), with a vent up the back (`vent` of its length).
            top = self.waist_z - opts.get('top', .03)
            hem = self.floor + opts.get('hem', .5) * (self.waist_z - self.floor)
            m = min(top - c.z, c.z - hem)
            if c.y < 0: m = min(m, abs(c.x) - (opts.get('open', .04) + opts.get('spread', .2) * max(0., top - c.z)))
            else: m = min(m, max(abs(c.x) - .006, c.z - (hem + opts.get('vent', .45) * (top - hem))))
            return m
        if b is None: return OUT
        if piece == 'shirt':
            if b in self.FOREARMS:
                cut = .3 if opts.get('sleeves') == 'rolled' else .94
                return c.z - (self.elbow.z - cut * (self.elbow.z - self.wrist.z))
            # One neckline across neck and torso bones (`collar`: + higher, - lower).
            collar = self.neck.z + .03 + opts.get('collar', 0.) - c.z
            if b in self.ARMS: return collar
            if b in self.TORSO: return min(collar, c.z - (self.waist_z - .07))
            if b == self.NECK: return collar
            return OUT
        if piece == 'jerkin':
            collar = self.neck.z + .015 - c.z
            if b in self.TORSO: m = collar
            elif b in self.ARMS: m = min(collar, .19 - abs(c.x))
            elif b == self.NECK: m = collar
            else: return OUT
            v_bottom = self.waist_z + .2
            if c.y < 0:   # the open V front
                m = min(m, max(abs(c.x) - (.012 + max(0., c.z - v_bottom) * .26), v_bottom - c.z))
            return min(m, c.z - (self.waist_z - .11))
        if piece == 'vest':
            # A sleeveless vest or waistcoat (the Crossroads trio, 2026-11-24): deep armholes, open down the front and
            # wider at the chest (`open`, `lapel`), from a collar at the neck's base to `bottom` below the waist (negative:
            # cropped above it).
            collar = self.neck.z + opts.get('collar', .005) - c.z
            if b in self.TORSO or b == self.NECK: m = collar
            elif b in self.ARMS: m = min(collar, abs(self.shoulder.x) - opts.get('armhole', .035) - abs(c.x))
            else: return OUT
            if c.y < 0:
                m = min(m, abs(c.x) - (opts.get('open', .03) + max(0., c.z - (self.waist_z + opts.get('lapel_from', .1))) * opts.get('lapel', .35)))
            return min(m, c.z - (self.waist_z - opts.get('bottom', .06)))
        if piece == 'belt':
            if b not in self.TORSO and b not in self.LEGS: return OUT
            return opts.get('width', .052) * .5 - abs(c.z - (self.waist_z - .02 + opts.get('z', 0.)))
        if piece == 'sash':   # a pirate's sash (2026-11-02): a broad band wound round the waist, its knotted end down one thigh
            if b not in self.TORSO and b not in self.LEGS: return OUT
            zc = self.waist_z - .01 + opts.get('z', 0.)
            band = opts.get('width', .09) * .5 - abs(c.z - zc)
            side = (1. if self.shoulder.x > 0 else -1.) * opts.get('side', 1.)   # +1: his left
            tail = min(.028 - abs(c.x - side * .145), zc - c.z + .01, c.z - (zc - opts.get('hang', .24)), .03 - c.y, c.y + .07)   # on the hip's side-front
            return max(band, tail)
        if piece == 'trousers':
            if b in self.LEGS | self.TORSO:   # waistband to the boots, tucked in
                # (`hem`: down to that far over the ankle instead, over low shoes: the businessman's suit, 2026-11-17)
                return min(self.waist_z + .01 - opts.get('drop', 0.) - c.z, c.z - (self.ankle.z + opts['hem'] if 'hem' in opts else self.boot_top() - .07))   # (`drop`: no higher than that below the waist, under a robe)
            return OUT
        if piece == 'tie':   # a necktie (the businessman, 2026-11-17): from the knot under the collar down the shirt front to the belt
            if b not in self.TORSO and b != self.NECK: return OUT
            top, end = self.neck.z + .005, self.waist_z + .015
            u = clamp((top - c.z) / max(1e-3, top - end))
            half = .017 + .022 * min(1., u * 4.) - .012 * clamp((u - .93) / .07)   # the knot narrow, the blade widening, its point
            return min(half - abs(c.x), top - c.z, c.z - end, -c.y - .01)
        if piece == 'boots':   # the shaft; boot_feet makes the feet
            if b not in self.FEET and b not in self.LEGS: return OUT
            return min(self.boot_top(opts) - c.z, c.z - (self.ankle.z + .045))
        if piece == 'bootstrap':   # buckled straps round a boot's shaft (the captain's): `at` fractions up it, `width` wide
            if b not in self.FEET and b not in self.LEGS: return OUT
            return max(opts.get('width', .02) * .5 - abs(c.z - z) for z in self.strap_heights(opts))
        if piece == 'cap':
            if b != self.HEAD: return OUT
            # A knit cap pulled down: just above the brows at the front,
            # over the tops of the ears at the sides, to the nape at the back.
            t = min(1., max(0., (c.y - self.head.y + .05) / .1))
            return c.z - (self.brow_z + .01 - .055 * t)
        if piece == 'helmet':   # a plain steel skull cap, a little higher at the brow
            if b != self.HEAD: return OUT
            t = clamp((c.y - self.head.y + .05) / .1)
            return c.z - (self.brow_z + .014 - .065 * t)
        if piece == 'kerchief':   # a headscarf: hairline at the front, over the ears, to the nape
            if b not in (self.HEAD, self.NECK): return OUT
            t = clamp((c.y - self.head.y + .04) / .1)
            side = clamp((abs(c.x) - .06) / .03)
            return c.z - (self.brow_z + .015 - .025 * side * (1. - t) - .1 * t)
        if piece == 'cuirass':   # a steel breastplate and backplate over the coat
            if b in self.ARMS: m = .15 - abs(c.x)
            elif b in self.TORSO or b == self.NECK: m = 1.
            else: return OUT
            return min(m, self.neck.z - .025 - c.z, c.z - (self.waist_z - .05))
        if piece == 'gambeson':   # a quilted coat: sleeves to the wrist, closed high collar, to the upper thigh
            collar = self.neck.z + .035 - c.z
            if b in self.FOREARMS: return min(collar, c.z - (self.elbow.z - .9 * (self.elbow.z - self.wrist.z)))
            if b in self.ARMS or b == self.NECK: return collar
            if b in self.TORSO | self.LEGS: return min(collar, c.z - (self.waist_z - .16))
            return OUT
        if piece in ('coat', 'furcollar'):
            # Bobert's coat: a long open wool coat, sleeves to `sleeve` of the forearm
            # (his knitted cuffs show below), its front open all the way down, wider
            # at the chest (the lapels fall back), to `bottom` below the waist.
            # The fur collar is the same cut kept to a band `depth` below its neckline.
            collar = self.neck.z + .02 - c.z
            if b in self.FOREARMS:
                if piece == 'furcollar': return OUT
                m = min(collar, c.z - (self.elbow.z - opts.get('sleeve', .8) * (self.elbow.z - self.wrist.z)))
            elif b in self.ARMS or b == self.NECK: m = collar
            elif b in self.TORSO | self.LEGS: m = min(collar, c.z - (self.waist_z - opts.get('bottom', .16)))
            else: return OUT
            if c.y < 0 and b not in self.FOREARMS and abs(c.x) < .2:
                m = min(m, abs(c.x) - (opts.get('open', .04) + max(0., c.z - (self.waist_z + .12)) * opts.get('lapel', .5)))
            if piece == 'furcollar':
                m = min(m, c.z - (self.neck.z - opts.get('depth', .09)))
                if b in self.ARMS: m = min(m, .17 - abs(c.x))
            return m
        if piece == 'scarf':   # wound round the neck, an end hanging down the chest on his left
            if b not in self.TORSO and b != self.NECK and b not in self.ARMS: return OUT
            wrap = min(self.neck.z + opts.get('up', .045) - c.z, c.z - (self.neck.z - .045), .12 - abs(c.x))
            side = opts.get('side', 1.) * (1. if self.shoulder.x > 0 else -1.)   # +1: his left
            end = min(.032 - abs(c.x - side * .045), c.z - (self.waist_z + opts.get('hang', .1)), -c.y, self.neck.z - c.z)
            return max(wrap, end)
        if piece == 'cuff':   # a knitted wrist warmer (or a band on one): `from`..`to` down the forearm (0 elbow, 1 wrist)
            if b not in self.FOREARMS: return OUT
            u = self.forearm_u(c); L = self.elbow.z - self.wrist.z
            return min(u - opts.get('from', .7), opts.get('to', .98) - u) * L
        if piece == 'bib':   # a leather apron's bib: the chest front, from below the collarbones down over the apron's top,
            if b not in self.TORSO and b != self.NECK and b not in self.ARMS: return OUT
            top = self.neck.z - .1
            bib = min(top - c.z, .135 - abs(c.x), -c.y + .01, c.z - (self.waist_z - .1))
            # and a strap from each top corner up over the shoulder, down to the shoulder blades behind.
            strap = min(.02 - abs(abs(c.x) - .105), c.z - (top - .04 if c.y < 0 else self.neck.z - .2))
            return max(bib, strap)
        if piece == 'mail':   # a mail shirt: sleeves just past the elbow, a high collar, to the hips (mailskirt hangs below)
            collar = self.neck.z + .02 - c.z
            if b in self.FOREARMS: return c.z - (self.elbow.z - opts.get('sleeve', .22) * (self.elbow.z - self.wrist.z))
            if b in self.ARMS or b == self.NECK: return collar
            if b in self.TORSO | self.LEGS: return min(collar, c.z - (self.waist_z - .1))
            return OUT
        if piece == 'mailskirt':   # cut from the skirt helper: from the waist to `bottom` below it, bridging the legs
            return min(self.waist_z + .02 - c.z, c.z - (self.waist_z - opts.get('bottom', .3)))
        if piece == 'pauldron':   # a plate over each shoulder cap, a `drop` down the upper arm
            if b not in self.ARMS and b not in self.TORSO: return OUT
            return min(c.z - (self.shoulder.z - opts.get('drop', .12)), abs(c.x) - (abs(self.shoulder.x) - opts.get('inner', .05)))
        if piece == 'vambrace':   # a plate round the forearm, below the elbow to above the wrist
            if b not in self.FOREARMS: return OUT
            u = self.forearm_u(c); L = self.elbow.z - self.wrist.z
            return min(u - .18, .9 - u) * L
        if piece == 'trim':   # a band along the edges of another piece (`of`), `width` wide: brass edging on plate
            m = self.margin(i, opts['of_opts']['piece'], opts['of_opts'])
            if m <= -1.: return -1.
            m = min(m, opts.get('width', .02) - m)
            # Only above or below a height (from the waist): a coat's trim stops where its skirts are joined on under the belt.
            if 'above' in opts: m = min(m, c.z - (self.waist_z + opts['above']))
            if 'below' in opts: m = min(m, (self.waist_z + opts['below']) - c.z)
            return m
        if piece == 'robe':   # a robe's body: a close round collar, sleeves to the wrist (the hand isn't cloth), to the upper thigh
            collar = self.neck.z + opts.get('collar', .02) - c.z
            if b in self.FOREARMS and 'sleeve' in opts: return min(collar, c.z - (self.elbow.z - opts['sleeve'] * (self.elbow.z - self.wrist.z)))
            if b in self.FOREARMS | self.ARMS or b == self.NECK: return collar
            if b in self.TORSO | self.LEGS: return min(collar, c.z - (self.waist_z - opts.get('tail', .16)))
            return OUT
        if piece == 'bodice':   # sleeveless, square-ish neckline lower at the front, to the waist
            front = clamp((-c.y - .02) / .04) * clamp((.095 - abs(c.x)) / .03)   # square front, straps beside it
            m = self.neck.z - .01 - .1 * front - c.z
            if b in self.ARMS: m = min(m, .17 - abs(c.x))
            elif b not in self.TORSO and b != self.NECK: return OUT
            return min(m, c.z - (self.waist_z - .06))
        if piece == 'sandal':   # (2027-01-02, the tiefling) a thin sole under a bare foot and a strap behind the toes
            if b not in self.FEET: return OUT
            strap = .009 - abs(c.y - (self.ankle.y - opts.get('strap', .105)))
            return max(.013 - (c.z - self.floor), strap)
        raise ValueError(piece)

    def covers(self, i, piece, opts):
        """Whether the garment hides the skin at vertex i (boots: the whole foot).
        Skin stays 2 cm in under each hem, so looking up under a brim or cuff
        shows skin, not the inside of the body."""
        if piece == 'boots' and self.bone[i] in self.FEET | self.LEGS and self.co[i].z < self.boot_top(opts) - .02: return True
        return self.margin(i, piece, opts) > .02


def tatter_hem(c, amount):
    """Torn cloth: every edge pulled back a jagged 0.5..4 cm (smooth enough to cut cleanly)."""
    n = (math.sin(c.x * 61 + c.z * 23) + math.sin(c.y * 47 - c.z * 71 + 1.3) + math.sin((c.x + c.y) * 113 + 2.1)) / 3.
    return amount * (.022 + .017 * n)


def tatter_holes(c, amount):
    """And worn through in a few places: negative (no cloth) inside small blobs, a few cm across."""
    n = math.sin(c.x * 41 + c.z * 23 + .4) * math.sin(c.y * 43 - c.z * 17 + .7) * math.sin(c.z * 29 + c.x * 11)
    n *= .55 + .45 * math.sin(c.x * 9 - c.y * 13 + c.z * 7 + 1.1)   # unevenly: some places worn more than others
    return (.62 * (2. - min(amount, 1.2)) - n) * .06


# Per piece: distance out from the skin, cloth thickness, and whether the skin under it goes.
PIECES = {
    'shirt':    dict(offset=.006, thickness=.0035, hides=True),
    'trousers': dict(offset=.007, thickness=.004, hides=True),
    'boots':    dict(offset=.011, thickness=.005, hides=True),
    'jerkin':   dict(offset=.015, thickness=.005, hides=False),
    'vest':     dict(offset=.014, thickness=.005, hides=False),
    'belt':     dict(offset=.027, thickness=.006, hides=False),
    'sash':     dict(offset=.02, thickness=.005, hides=False),
    'cap':      dict(offset=.012, thickness=.006, hides=True),
    'helmet':   dict(offset=.018, thickness=.004, hides=True),
    'kerchief': dict(offset=.01, thickness=.003, hides=True),
    'gambeson': dict(offset=.016, thickness=.012, hides=True),
    'cuirass':  dict(offset=.034, thickness=.006, hides=False),
    'bodice':   dict(offset=.013, thickness=.004, hides=False),
    'skirt':    dict(offset=.005, thickness=.004, hides=False),   # its legs are hidden in build()
    'apron':    dict(offset=.011, thickness=.003, hides=False),
    'bib':      dict(offset=.016, thickness=.004, hides=False),
    'mail':     dict(offset=.02, thickness=.004, hides=True),
    'mailskirt': dict(offset=.024, thickness=.004, hides=False),
    'pauldron': dict(offset=.052, thickness=.007, hides=False),
    'vambrace': dict(offset=.03, thickness=.005, hides=False),
    'trim':     dict(offset=0., thickness=.006, hides=False),
    'robe':     dict(offset=.012, thickness=.005, hides=True),    # long sleeves flaring wide at the wrist (`flare`); the skirt hangs below   # offset: just over the piece it edges (make_piece)
    'coat':     dict(offset=.019, thickness=.008, hides=True),
    'furcollar': dict(offset=.03, thickness=.016, hides=False),
    'sandal':   dict(offset=.003, thickness=.006, hides=False),
    'scarf':    dict(offset=.024, thickness=.014, hides=False),
    'cuff':     dict(offset=.01, thickness=.006, hides=False),
    'coatskirt': dict(offset=.03, thickness=.007, hides=False),   # cut from the skirt helper, over the breeches
    'bootstrap': dict(offset=.02, thickness=.004, hides=False),
    'tie':      dict(offset=.011, thickness=.004, hides=False),   # over the shirt, under the coat
}


def fabric_gain(name, folder=CLOTH, cache={}):
    """1 / mean linear luminance of a fabric's colour map."""
    if name not in cache:
        import numpy as np
        img = bpy.data.images.load(str(folder / f'{name}_diff_2k.jpg')); img.scale(256, 256)
        a = np.array(img.pixels[:]).reshape(-1, 4)[:, :3]
        lin = np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
        cache[name] = round(1. / float((lin @ np.array([.2126, .7152, .0722])).mean()), 3)
        bpy.data.images.remove(img)
    return cache[name]


def box_uv(obj, tile_cm):
    """Fabric UVs: per face, project on its dominant axis, one repeat per tile_cm."""
    me = obj.data
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv = me.uv_layers.new(name='UVMap')
    s = 100. / tile_cm
    for poly in me.polygons:
        n = poly.normal; ax = max(range(3), key=lambda k: abs(n[k]))
        for li in poly.loop_indices:
            co = obj.matrix_world @ me.vertices[me.loops[li].vertex_index].co
            u, v = [(co.y, co.z), (co.x, co.z), (co.x, co.y)][ax]
            uv.data[li].uv = (u * s, v * s)


def relax_hems(bm, iterations=8):
    """Region edges follow the body's quads and zig-zag; walk each hem toward
    the line through its neighbours so it reads as a cut, sewn edge."""
    ring = {}
    for e in bm.edges:
        if e.is_boundary:
            a, b = e.verts; ring.setdefault(a, []).append(b); ring.setdefault(b, []).append(a)
    ring = {v: n for v, n in ring.items() if len(n) == 2}
    for _ in range(iterations):
        for k in (.5, -.53):   # Taubin: smooth without shrinking the loop
            new = {v: v.co + k * ((n[0].co + n[1].co) * .5 - v.co) for v, n in ring.items()}
            for v, co in new.items(): v.co = co


def cut_along(bm, margin):
    """Keep the part of the surface where margin > 0, cut exactly on margin = 0.
    A vertex that lies close to the line is slid onto it (no sliver faces);
    other crossing edges are split at the crossing (skin weights interpolated)
    and each face crossed is split between its two points on the line."""
    m = bm.verts.layers.float.new('margin')
    bm.verts.ensure_lookup_table()
    for v in bm.verts: v[m] = margin[v.index]
    crossing = lambda e: (e.verts[0][m] > 0 and e.verts[1][m] < 0) or (e.verts[0][m] < 0 and e.verts[1][m] > 0)
    snap = {}
    for e in [e for e in bm.edges if crossing(e)]:
        a, b = e.verts; t = a[m] / (a[m] - b[m])
        if t < .25: snap.setdefault(a, []).append(a.co.lerp(b.co, t))
        elif t > .75: snap.setdefault(b, []).append(a.co.lerp(b.co, t))
    for v, points in snap.items():
        v.co = sum(points, Vector()) / len(points); v[m] = 0.
    for e in [e for e in bm.edges if crossing(e)]:
        a, b = e.verts; t = a[m] / (a[m] - b[m])
        _, v = bmesh.utils.edge_split(e, a, t)
        v[m] = 0.
    for f in list(bm.faces):
        if not (any(v[m] > 0 for v in f.verts) and any(v[m] < 0 for v in f.verts)): continue
        on = [v for v in f.verts if v[m] == 0.]
        if len(on) == 2 and not bm.edges.get(on): bmesh.utils.face_split(f, on[0], on[1])
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if any(v[m] < 0 for v in f.verts)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.verts.layers.float.remove(m)


def boot_feet(body, boots, platform=0., opts={}):
    """No toes in a boot: each boot foot is new geometry, the convex hull of
    that foot (flat sole, rounded toe box, heel) remeshed, smoothed and pushed
    out like the rest of the cloth, skinned from the body and joined to the
    shaft cut from the leg. `platform` (a fraction of the body's height; the
    pirate captain's, 2026-11-02) sets the boot on a tall platform sole and
    block heel: the build then stands him on them."""
    cut = body.ankle.z + opts.get('cut', .045)   # (`cut`: a low shoe's, the lady in red, 2026-12-13)
    out = opts.get('offset', PIECES['boots']['offset']) + opts.get('thickness', PIECES['boots']['thickness'])
    left = 1. if body.shoulder.x > 0 else -1.
    for side in (1., -1.):
        hull = bmesh.new()
        for i, c in enumerate(body.co):
            if c.x * side > 0 and c.z < cut + .02 and body.bone[i] in Body.FEET | Body.LEGS: hull.verts.new(c)
        bmesh.ops.convex_hull(hull, input=hull.verts)
        bmesh.ops.delete(hull, geom=[v for v in hull.verts if not v.link_faces], context='VERTS')
        me = bpy.data.meshes.new('boot_foot'); hull.to_mesh(me); hull.free()
        foot = bpy.data.objects.new('boot_foot', me); bpy.context.collection.objects.link(foot)
        activate(foot)
        rm = foot.modifiers.new('Even', 'REMESH'); rm.mode = 'VOXEL'; rm.voxel_size = .006
        sm = foot.modifiers.new('Round', 'SMOOTH'); sm.factor = .8; sm.iterations = 12
        for m in list(foot.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
        bm = bmesh.new(); bm.from_mesh(me); bm.normal_update()
        for v in bm.verts: v.co += v.normal * out
        bm.to_mesh(me); bm.free()
        # The body's skin weights onto the new foot.
        dt = foot.modifiers.new('Weights', 'DATA_TRANSFER'); dt.object = body.obj
        dt.use_vert_data = True; dt.data_types_verts = {'VGROUP_WEIGHTS'}; dt.vert_mapping = 'POLYINTERP_NEAREST'
        dt.layers_vgroup_select_src = 'ALL'; dt.layers_vgroup_select_dst = 'NAME'
        bpy.ops.object.datalayout_transfer(modifier=dt.name); bpy.ops.object.modifier_apply(modifier=dt.name)
        foot.modifiers.new('Armature', 'ARMATURE').object = body.rig
        foot.data.materials.append(boots.data.materials[0])
        blocks = platform_blocks(body, foot, platform * (body.top - body.floor), 'foot_l' if side == left else 'foot_r', boots) if platform > 0. else []
        bpy.ops.object.select_all(action='DESELECT'); foot.select_set(True); boots.select_set(True)
        for b in blocks: b.select_set(True)
        bpy.context.view_layer.objects.active = boots; bpy.ops.object.join()


def platform_blocks(body, foot, height, bone, boots):
    """A platform boot's sole (the pirate captain's): a thick block under the front of the foot and a block heel
    under its back, an arch between them, each `height` tall, a little wider at the ground. Rigid on the foot."""
    co = [v.co.copy() for v in foot.data.vertices]
    zb = min(c.z for c in co)
    sole = [c for c in co if c.z < zb + .012]
    y0, y1 = min(c.y for c in sole), max(c.y for c in sole)   # toe (front, -Y) and heel
    L = y1 - y0
    made = []
    for name, keep in (('platform_front', lambda c: c.y < y0 + .56 * L), ('platform_heel', lambda c: c.y > y1 - .3 * L)):
        pts = [c for c in sole if keep(c)]
        cx, cy = sum(c.x for c in pts) / len(pts), sum(c.y for c in pts) / len(pts)
        bm = bmesh.new()
        for c in pts:
            bm.verts.new((cx + (c.x - cx) * 1.1, cy + (c.y - cy) * 1.02, zb + .006))
            bm.verts.new((cx + (c.x - cx) * 1.24, cy + (c.y - cy) * 1.07, zb - height))
        bmesh.ops.convex_hull(bm, input=bm.verts)
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
        obj = new_object(name, bm)
        activate(obj)
        bv = obj.modifiers.new('Edge', 'BEVEL'); bv.width = .004; bv.segments = 2; bv.limit_method = 'ANGLE'
        bpy.ops.object.modifier_apply(modifier=bv.name)
        obj.vertex_groups.new(name=bone).add([v.index for v in obj.data.vertices], 1., 'REPLACE')
        obj.modifiers.new('Armature', 'ARMATURE').object = body.rig
        obj.data.materials.append(boots.data.materials[0])
        made.append(obj)
    return made


def make_hardware(info, spec, material):
    """Brass on the captain's clothes (2026-11-02): a buckle on each boot strap and the belt, buttons down the
    coat's front edges and the waistcoat. Each piece is rigid on the bone under it. `spec` is the spec's
    `hardware`; it reads the outfit's boots straps, belt, coat and jerkin for where they are."""
    from mathutils.bvhtree import BVHTree
    outfit = spec['_outfit']
    polys = [tuple(p.vertices) for p in info.obj.data.polygons]
    bvh = BVHTree.FromPolygons([tuple(c) for c in info.co], polys)
    left = 1. if info.shoulder.x > 0 else -1.
    item = lambda piece: next((it for it in outfit if it['piece'] == piece), None)
    off = lambda it: it.get('offset', PIECES[it['piece']]['offset']) + PIECES[it['piece']]['thickness']
    parts = []

    def surface(origin, direction):
        hit, n, face, _ = bvh.ray_cast(Vector(origin), Vector(direction).normalized())
        if hit is None: return None
        bone = info.bone[min(polys[face], key=lambda k: (info.co[k] - hit).length)]
        return hit, n.normalized(), bone

    def frame(n, up=Vector((0, 0, 1))):
        right = up.cross(n).normalized(); up = n.cross(right).normalized()
        return Matrix((right, n, up)).transposed().to_4x4()

    def add(bm, bone):
        obj = new_object('hardware', bm)
        obj.vertex_groups.new(name=bone).add([v.index for v in obj.data.vertices], 1., 'REPLACE')
        parts.append(obj)

    def box(bm, M, centre, size):
        bmesh.ops.create_cube(bm, size=1., matrix=M @ Matrix.Translation(centre) @ Matrix.Diagonal((*size, 1.)))

    def buckle(at, n, bone, w, h, bar, t, up=Vector((0, 0, 1))):
        bm = bmesh.new()
        M = Matrix.Translation(at + n * t * .5) @ frame(n, up)
        for sz in (-1, 1): box(bm, M, Vector((0, 0, sz * (h - bar) * .5)), (w, t, bar))
        for sx in (-1, 1): box(bm, M, Vector((sx * (w - bar) * .5, 0, 0)), (bar, t, h))
        box(bm, M, Vector((0, t * .35, 0)), (w * .9, t * .6, bar * .55))   # the prong across it
        add(bm, bone)

    def button(at, n, bone, r):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=1.,
                                  matrix=Matrix.Translation(at + n * r * .3) @ frame(n) @ Matrix.Diagonal((r, r * .45, r, 1.)))
        add(bm, bone)

    boots, straps = item('boots'), item('bootstrap')
    if spec.get('boot_buckles') and straps:
        straps = dict(straps, boots_opts=boots)
        for z in info.strap_heights(straps):
            for side in (left, -left):
                calf = 'calf_l' if side == left else 'calf_r'
                leg = [c for i, c in enumerate(info.co) if info.bone[i] in (calf, 'foot_l' if side == left else 'foot_r') and abs(c.z - z) < .012]
                if not leg: continue
                cx, cy = sum(c.x for c in leg) / len(leg), sum(c.y for c in leg) / len(leg)
                d = Vector((side * .75, -.66, 0)).normalized()
                got = surface((cx + d.x * .3, cy + d.y * .3, z), -d)
                if got:
                    hit, n, _ = got
                    w = straps.get('width', .02)
                    buckle(hit + n * off(straps), n, calf, w * 1.35, w * 1.2, w * .22, .004)
    belt = item('belt')
    if spec.get('belt_buckle') and belt:
        z = info.waist_z - .02 + belt.get('z', 0.)
        got = surface((0., -.5, z), (0, 1, 0))
        if got:
            hit, n, bone = got
            buckle(hit + n * off(belt), n, 'pelvis', .07, .055, .011, .006)
    coat = item('coat')
    if spec.get('coat_buttons') and coat:
        k = spec['coat_buttons']
        for j in range(k):
            z = info.waist_z + .05 + (spec.get('coat_button_top', .2) - .05) * j / max(1, k - 1)
            for sx in (-1, 1):
                x = sx * (coat.get('open', .04) + max(0., z - (info.waist_z + .12)) * coat.get('lapel', .5) + .032)
                got = surface((x, -.5, z), (0, 1, 0))
                if got:
                    hit, n, bone = got
                    button(hit + n * off(coat), n, bone, .0075)
    vest = item('jerkin')
    if spec.get('waistcoat_buttons') and vest:
        k = spec['waistcoat_buttons']
        for j in range(k):
            z = info.waist_z + .03 + .14 * j / max(1, k - 1)
            got = surface((0., -.5, z), (0, 1, 0))
            if got:
                hit, n, bone = got
                button(hit + n * off(vest), n, bone, .0055)
    if not parts: return []
    bpy.ops.object.select_all(action='DESELECT')
    for p in parts: p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = parts[0]; obj.name = 'hardware'
    for p in obj.data.polygons: p.use_smooth = True
    obj.modifiers.new('Armature', 'ARMATURE').object = info.rig
    obj.data.materials.append(material)
    box_uv(obj, TILE_CM[spec.get('fabric', 'metal_plate_02')])
    print('CHUCK_HARDWARE', len(obj.data.vertices))
    return [obj]


PLATE = {'helmet', 'cuirass', 'pauldron', 'vambrace'}   # hard edges: their hems are relaxed further


def hem_iterations(piece):
    return 24 if piece in PLATE else 30 if piece == 'trim' else 8


def rolled_trim(body, opts, material):
    """A `rolled` trim: a brass tube of `radius` swept along every edge of the
    piece it trims (`of`), wrapped round the plate's edge, so it reads as a clean
    rolled rim however coarse the body under it."""
    base = opts['of_opts']; of = base['piece']
    obj = body.obj.copy(); obj.data = body.obj.data.copy(); obj.name = 'trim_path'
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new(); bm.from_mesh(obj.data)
    cut_along(bm, [body.margin(i, of, base) for i in range(len(body.co))])
    relax_hems(bm, hem_iterations(of))
    bm.normal_update()
    out = base.get('offset', PIECES[of]['offset']) + PIECES[of]['thickness'] * .5
    for v in bm.verts: v.co += v.normal * out
    loops, seen = [], set()
    nxt = {}
    for e in bm.edges:
        if e.is_boundary:
            a, b = e.verts; nxt.setdefault(a, []).append(b); nxt.setdefault(b, []).append(a)
    for start in list(nxt):
        if start in seen or len(nxt[start]) != 2: continue
        loop, prev, cur = [start], None, start
        seen.add(start)
        while True:
            step = next((n for n in nxt[cur] if n is not prev and len(nxt[n]) == 2), None)
            if step is None or step is start or step in seen: break
            loop.append(step); seen.add(step); prev, cur = cur, step
        if len(loop) > 8: loops.append([v.co.copy() for v in loop])
    bm.free(); bpy.data.objects.remove(obj)
    r, sides = opts.get('radius', .005), 8
    tb = bmesh.new()
    if 'above' in opts or 'below' in opts:
        # Only along the edges above (or below) a height from the waist (the captain's coat, 2026-11-02: not along
        # the seam where its skirts join on under the belt): each loop split into open runs there, capped.
        ok = lambda p: ('above' not in opts or p.z > body.waist_z + opts['above']) and ('below' not in opts or p.z < body.waist_z + opts['below'])
        for pts in loops:
            flags = [ok(p) for p in pts]
            if all(flags): continue   # whole loops are swept below as before
            n = len(pts)
            start = next(k for k in range(n) if not flags[k])
            run = []
            for j in range(1, n + 1):
                k = (start + j) % n
                if flags[k]: run.append(pts[k])
                if (not flags[k] or j == n) and run:
                    if len(run) > 3: tube(tb, run, [r] * len(run), sides)
                    run = []
        loops = [pts for pts in loops if all(ok(p) for p in pts)]
    for pts in loops:
        n = len(pts)
        rings = []
        for k in range(n):
            d = (pts[(k + 1) % n] - pts[k - 1]).normalized()
            side = d.cross(Vector((0, 0, 1)))
            if side.length < 1e-4: side = Vector((1, 0, 0))
            side.normalize(); up = side.cross(d).normalized()
            rings.append([tb.verts.new(pts[k] + (side * math.cos(2 * math.pi * j / sides) + up * math.sin(2 * math.pi * j / sides)) * r) for j in range(sides)])
        for k in range(n):
            a, b = rings[k], rings[(k + 1) % n]
            for j in range(sides): tb.faces.new((a[j], a[(j + 1) % sides], b[(j + 1) % sides], b[j]))
    trim = new_object('trim', tb)
    trim.data.materials.append(material)
    for poly in trim.data.polygons: poly.use_smooth = True
    skin_from_body(trim, body)
    box_uv(trim, TILE_CM[opts['fabric']])
    return trim, [False] * len(body.co)


def rigidify(obj, info, weights):
    """Plate that keeps its shape: every vertex on the same few bones, by side
    (`rigid` = {bone stem: weight}, e.g. upperarm 0.75, clavicle 0.25), so a
    pauldron turns with the shoulder instead of bending like a sleeve."""
    left = 1. if info.shoulder.x > 0 else -1.
    for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
    for v in obj.data.vertices:
        sx = '_l' if v.co.x * left > 0 else '_r'
        for stem, w in weights.items():
            g = obj.vertex_groups.get(stem + sx) or obj.vertex_groups.new(name=stem + sx)
            g.add([v.index], w, 'REPLACE')


def smooth_chest(obj, body):
    """Loose cloth over the chest: each point of its front laid on the curved face through the cloth in a ring 2.5 to 8 cm round
    it, so nothing small of the body under it shows (the points are densest just there, and the near ones would only repeat it)."""
    import numpy as np
    from mathutils.kdtree import KDTree
    me = obj.data; side = abs(body.shoulder.x)
    front = [v for v in me.vertices if v.co.y < body.hips.y and abs(v.co.x) < side + .01 and body.waist_z < v.co.z < body.neck.z - .02]
    for _ in range(3):
        tree = KDTree(len(front)); P = np.array([tuple(v.co) for v in front]); drawn = []
        for i, v in enumerate(front): tree.insert(v.co, i)
        tree.balance()
        for v in front:
            near = [(i, r) for _, i, r in tree.find_range(v.co, .08) if r > .025]
            if len(near) < 12: drawn.append(v.co.y); continue
            q = P[[i for i, _ in near]]; w = np.array([1. - r / .09 for _, r in near]) ** .5
            x, z = q[:, 0] - v.co.x, q[:, 2] - v.co.z
            A = np.c_[np.ones(len(q)), x, z, x * x, .05 * z * z] * w[:, None]
            drawn.append(min(v.co.y + .02, max(v.co.y - .02, float(np.linalg.lstsq(A, q[:, 1] * w, rcond=1e-3)[0][0]))))
        for v, y in zip(front, drawn): v.co.y += (y - v.co.y) * min(1., max(0., (side - .02 - abs(v.co.x)) / .04))
    me.update()


def make_piece(body, piece, opts, material):
    if piece == 'trim' and opts.get('rolled'): return rolled_trim(body, opts, material)
    p = dict(PIECES[piece])
    if 'offset' in opts: p['offset'] = opts['offset']   # layered armour: each layer over the last
    if piece == 'trim':   # just proud of the outer face of the piece it edges
        base = opts['of_opts']
        p['offset'] = base.get('offset', PIECES[base['piece']]['offset']) + PIECES[base['piece']]['thickness'] + .005
    keep = [body.covers(i, piece, opts) for i in range(len(body.co))]
    obj = body.obj.copy(); obj.data = body.obj.data.copy(); obj.name = f'{piece}'
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new(); bm.from_mesh(obj.data)
    cut_along(bm, [body.margin(i, piece, opts) for i in range(len(body.co))])
    relax_hems(bm, hem_iterations(piece))   # plates and narrow bands show every zig-zag
    bm.normal_update()
    for v in bm.verts: v.co += v.normal * p['offset']
    if opts.get('loose'):   # (2027-01-02) hung, not fitted: a sleeve `loose` wider all along, easing in from the shoulder; the cloth over the trunk drawn smooth
        for sx in (-1, 1):
            S, E, W = (Vector((abs(j.x) * sx, j.y, j.z)) for j in (body.shoulder, body.elbow, body.wrist))
            for v in bm.verts:
                if (v.co.x - S.x) * sx < -.03: continue
                A, B = (S, E) if (v.co - E).dot((E - S).normalized()) < 0 else (E, W)
                d = (B - A).normalized(); t = (v.co - A).dot(d) / (B - A).length + (0. if A is S else 1.)
                radial = (v.co - A) - d * (v.co - A).dot(d)
                if radial.length < 1e-4: continue
                k = min(1., max(0., (t - .15) / opts.get('loose_by', 1.4)))
                v.co += radial.normalized() * opts['loose'] * k * (1. + .1 * math.sin(3. * math.atan2(radial.y, radial.z) + 7. * t))
                v.co.z -= opts['loose'] * .5 * k * (1. if radial.z < 0 else 0.)   # the cloth hangs below the arm
        if opts.get('blouse'):   # drawn up over the girdle
            for v in bm.verts:
                if abs(v.co.x) < abs(body.shoulder.x): v.co += Vector((v.co.x, v.co.y - body.hips.y, 0.)).normalized() * opts['blouse'] * math.exp(-((v.co.z - body.waist_z - .045) / .05) ** 2)
    if piece == 'robe' and opts.get('flare'):
        # Bell sleeves: pushed out from the forearm's own line, from mid-forearm to a wide cuff at the wrist.
        for sx in (-1, 1):
            e = Vector((abs(body.elbow.x) * sx, body.elbow.y, body.elbow.z)); w = Vector((abs(body.wrist.x) * sx, body.wrist.y, body.wrist.z))
            d = w - e; L = d.length; d.normalize()
            for v in bm.verts:
                if v.co.x * sx < abs(body.shoulder.x) * .5: continue
                t = (v.co - e).dot(d) / L
                if t <= .3: continue
                radial = (v.co - e) - d * (v.co - e).dot(d)
                if radial.length > .09 or radial.length < 1e-4: continue
                k = min(1., (t - .3) / .7)
                v.co += radial.normalized() * opts['flare'] * k * k
                v.co += d * opts.get('cuff', .02) * k * k * k   # the cuff a little past the wrist
    bm.to_mesh(obj.data); bm.free()
    activate(obj)
    sm = obj.modifiers.new('Ease', 'CORRECTIVE_SMOOTH'); sm.factor = .5; sm.iterations = opts.get('ease', 4); sm.use_only_smooth = True; sm.use_pin_boundary = True
    bpy.ops.object.modifier_move_to_index(modifier=sm.name, index=0); bpy.ops.object.modifier_apply(modifier=sm.name)
    if opts.get('loose'): smooth_chest(obj, body)   # (after the easing, which brings the body's own shape back)
    sol = obj.modifiers.new('Cloth', 'SOLIDIFY'); sol.thickness = p['thickness']; sol.offset = 1.; sol.use_rim = True
    bpy.ops.object.modifier_move_to_index(modifier=sol.name, index=0); bpy.ops.object.modifier_apply(modifier=sol.name)
    obj.data.materials.clear(); obj.data.materials.append(material)
    if piece == 'boots': boot_feet(body, obj, opts.get('platform', 0.), opts)
    for poly in obj.data.polygons: poly.material_index = 0; poly.use_smooth = True
    box_uv(obj, TILE_CM[opts['fabric']])
    if opts.get('stars'): obj = add_stars(obj, opts['stars'], opts['_star_material'], body.obj)
    return obj, keep


def add_stars(obj, spec, material, body_obj):
    """(Zephyros, 2026-12-07: "give his purple robe some gold stars") Flat five-pointed gold stars laid on a piece's outer face,
    scattered evenly by area: each star's points follow the cloth (projected onto it), lifted just proud of it, and skinned as
    the cloth under it. `count`, `radius` (m), `inner` (the notches' radius over the points'), `seed`; `above`/`below` (m) keep
    them between two heights. Their material is another slot's (the trim's gold)."""
    import random
    rnd = random.Random(spec.get('seed', 11))
    R, inner, n_want = spec.get('radius', .02), spec.get('inner', .42), spec.get('count', 60)
    lo, hi = spec.get('below', -1.), spec.get('above', 9.)
    me = obj.data
    me.calc_loop_triangles()
    bvh = BVHTree.FromObject(obj, bpy.context.evaluated_depsgraph_get())
    skin = BVHTree.FromObject(body_obj, bpy.context.evaluated_depsgraph_get())
    # the outer face: triangles facing away from the body under them, with no more cloth over them
    tris, areas = [], []
    for tri in me.loop_triangles:
        c = sum((me.vertices[i].co for i in tri.vertices), Vector()) / 3
        if not lo < c.z < hi: continue
        nrm = tri.normal
        under = skin.find_nearest(c)
        if under[0] is None or (c - under[0]).dot(nrm) <= 0: continue
        hit = bvh.ray_cast(c + nrm * .0015, nrm, .05)
        if hit[0] is not None: continue
        tris.append(tri); areas.append(tri.area)
    if not tris: return obj
    kd = kdtree.KDTree(len(me.vertices))
    for v in me.vertices: kd.insert(v.co, v.index)
    kd.balance()
    groups = {g.index: g.name for g in obj.vertex_groups}
    total, placed, centres = sum(areas), 0, []
    bm = bmesh.new(); dl = bm.verts.layers.deform.verify()
    star_groups = {}
    tries = 0
    while placed < n_want and tries < n_want * 60:
        tries += 1
        x = rnd.uniform(0, total)
        for tri, a in zip(tris, areas):
            x -= a
            if x <= 0: break
        u, v = rnd.random(), rnd.random()
        if u + v > 1: u, v = 1 - u, 1 - v
        P = [me.vertices[i].co for i in tri.vertices]
        c = P[0] + (P[1] - P[0]) * u + (P[2] - P[0]) * v
        if any((c - o).length < R * 3.2 for o in centres): continue
        centres.append(c); placed += 1
        nrm = tri.normal.normalized()
        t1 = nrm.cross(Vector((0, 0, 1)))
        if t1.length < .2: t1 = nrm.cross(Vector((1, 0, 0)))
        t1.normalize(); t2 = nrm.cross(t1)
        spin = rnd.uniform(0, 2 * math.pi); r = R * rnd.uniform(.75, 1.15)
        ring = []
        for k in range(10):
            a = spin + k * math.pi / 5
            q = c + (t1 * math.cos(a) + t2 * math.sin(a)) * (r if k % 2 == 0 else r * inner)
            hit = bvh.find_nearest(q)
            if hit[0] is not None: q = hit[0] + hit[1].normalized() * .0012
            ring.append(q)
        hit = bvh.find_nearest(c)
        mid = (hit[0] + hit[1].normalized() * .0016) if hit[0] is not None else c + nrm * .0016
        vs = [bm.verts.new(q) for q in [mid] + ring]
        for k in range(10): bm.faces.new((vs[0], vs[1 + k], vs[1 + (k + 1) % 10]))
        # skinned as the cloth nearest each point
        for vv in vs:
            _, idx, _ = kd.find(vv.co)
            for g in me.vertices[idx].groups:
                if g.weight > 0: vv[dl][g.group] = g.weight
    bm.normal_update()
    stars = bpy.data.meshes.new(obj.name + '_stars'); bm.to_mesh(stars); bm.free()
    so = bpy.data.objects.new(obj.name + '_stars', stars); bpy.context.collection.objects.link(so)
    for gi, name in groups.items(): so.vertex_groups.new(name=name)   # (same order: the deform layer's indices are the cloth's)
    stars.materials.append(material)
    for poly in stars.polygons: poly.use_smooth = False
    bpy.ops.object.select_all(action='DESELECT'); so.select_set(True); obj.select_set(True)
    bpy.context.view_layer.objects.active = obj; bpy.ops.object.join()
    print(f'CHUCK_NPC_STARS {obj.name} placed={placed} of {n_want} surface_tris={len(tris)}')
    return obj


def soften_skirt(obj, info, opts={}):
    """A skirt mustn't split between the legs: the helper's weights follow each
    leg. Re-weight it to the hips, easing onto the thighs toward the hem (up
    to half), blended across the middle, so it sways with the stride."""
    left_x = info.rig.data.bones['thigh_l'].head_local.x   # which side is her left
    sign = 1. if left_x > 0 else -1.
    names = ('pelvis', 'thigh_l', 'thigh_r')
    for n in names:
        if n not in obj.vertex_groups: obj.vertex_groups.new(name=n)
    groups = {n: obj.vertex_groups[n] for n in names}
    keep = {g.index for g in groups.values()}
    rigged = {b.name for b in info.rig.data.bones}
    for v in obj.data.vertices:
        c = obj.matrix_world @ v.co
        leg = .5 * min(1., max(0., (info.waist_z - .05 - c.z) / max(.1, info.waist_z - .05 - info.floor)))
        if 'hem' in opts:   # a short dress goes with the thighs (a long skirt's sway would let the knees through it)
            t = min(1., max(0., (info.waist_z - .06 - c.z) / max(.1, info.waist_z - .06 - (info.hips.z - .14))))
            leg = .88 * t * t * (3. - 2. * t)
        left = min(1., max(0., .5 + sign * c.x / .2))
        for g in list(v.groups):
            if g.group not in keep and obj.vertex_groups[g.group].name in rigged:
                obj.vertex_groups[g.group].remove([v.index])
        groups['pelvis'].add([v.index], 1. - leg, 'REPLACE')
        groups['thigh_l'].add([v.index], leg * left, 'REPLACE')
        groups['thigh_r'].add([v.index], leg * (1. - left), 'REPLACE')


def stride_weights(info, c):
    """A long hem's hold at c: the hips at the waist, the thighs, the shins toward the ground (see stride_skirt)."""
    step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(min(1., max(0., (x - a) / (b - a))))
    sign = 1. if info.rig.data.bones['thigh_l'].head_local.x > 0 else -1.
    leg = .97 * step(info.waist_z - .15, info.hips.z - .3, c.z)
    shin = .95 * step(info.knee.z + .2, info.knee.z - .2, c.z)
    left = min(1., max(0., .5 + sign * c.x / .25))   # (evenly across, so the cloth runs straight from one leg to the other)
    return {'pelvis': 1. - leg, 'thigh_l': leg * left * (1. - shin), 'thigh_r': leg * (1. - left) * (1. - shin),
            'calf_l': leg * left * shin, 'calf_r': leg * (1. - left) * shin}


def stride_skirt(obj, info, opts):
    """(2027-01-02, the temple wizard: his boots came out through the side of his robe) A long robe for someone who braces
    and steps: fuller toward the hem by `stride` (a share of its width), falling in soft folds, and carried by both legs, the
    shins too, so a wide stance draws it out instead of going through it."""
    names = ('pelvis', 'thigh_l', 'thigh_r', 'calf_l', 'calf_r')
    for n in names:
        if n not in obj.vertex_groups: obj.vertex_groups.new(name=n)
    groups = {n: obj.vertex_groups[n] for n in names}
    rigged = {b.name for b in info.rig.data.bones}
    top, inv = info.waist_z - .1, obj.matrix_world.inverted()
    for v in obj.data.vertices:
        c = obj.matrix_world @ v.co
        for g in list(v.groups):
            if obj.vertex_groups[g.group].name in rigged: obj.vertex_groups[g.group].remove([v.index])
        for n, w in stride_weights(info, c).items():
            if w > 1e-4: groups[n].add([v.index], w, 'REPLACE')
        u = min(1., max(0., (top - c.z) / (top - info.floor)))
        d = Vector((c.x, c.y - info.hips.y, 0.)); r = d.length
        if r < 1e-4 or u <= 0.: continue
        a = math.atan2(d.y, d.x)
        fold = .55 * math.sin(9. * a + .6) + .3 * math.sin(14. * a + 2.1 + 1.5 * u) + .15 * math.sin(5. * a + 4.)
        wide = opts['stride'] * (1. + 1.1 * (d.y / r) ** 2)   # (deeper than wide: in a lunge it slants from the front leg to the back one)
        v.co = inv @ (c + d / r * (r * wide * u ** 1.1 + .016 * u ** .8 * fold))
    obj.data.update()


def seat_skirt(obj, info):
    """A skirt for someone who only ever sits (the old elf on her bench): it has
    to come forward over the lap and fall from the knees. Hips at the
    waistband easing onto the thighs by just under the hip joints, the thighs
    giving way to the calves across the knee; blended across the middle so it
    bridges the knees instead of splitting between them."""
    left_x = info.rig.data.bones['thigh_l'].head_local.x
    sign = 1. if left_x > 0 else -1.
    names = ('pelvis', 'thigh_l', 'thigh_r', 'calf_l', 'calf_r')
    for n in names:
        if n not in obj.vertex_groups: obj.vertex_groups.new(name=n)
    groups = {n: obj.vertex_groups[n] for n in names}
    keep = {g.index for g in groups.values()}
    rigged = {b.name for b in info.rig.data.bones}
    step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(min(1., max(0., (x - a) / (b - a))))
    for v in obj.data.vertices:
        c = obj.matrix_world @ v.co
        leg = step(info.waist_z - .03, info.hips.z - .08, c.z)
        shin = step(info.knee.z + .05, info.knee.z - .05, c.z)
        left = min(1., max(0., .5 + sign * c.x / .16))
        for g in list(v.groups):
            if g.group not in keep and obj.vertex_groups[g.group].name in rigged:
                obj.vertex_groups[g.group].remove([v.index])
        groups['pelvis'].add([v.index], 1. - leg, 'REPLACE')
        groups['thigh_l'].add([v.index], leg * (1. - shin) * left, 'REPLACE')
        groups['thigh_r'].add([v.index], leg * (1. - shin) * (1. - left), 'REPLACE')
        groups['calf_l'].add([v.index], leg * shin * left, 'REPLACE')
        groups['calf_r'].add([v.index], leg * shin * (1. - left), 'REPLACE')


def skirt_source(body):
    """MakeHuman's skirt helper (a weighted shell from waist to ankle that
    bridges the legs), as its own mesh to cut skirts and aprons from."""
    src = body.copy(); src.data = body.data.copy(); src.name = 'skirt_source'
    bpy.context.collection.objects.link(src)
    for m in list(src.modifiers):
        if m.type != 'ARMATURE': src.modifiers.remove(m)
    g = src.vertex_groups['helper-skirt'].index
    inside = [any(x.group == g and x.weight > .5 for x in v.groups) for v in src.data.vertices]
    bm = bmesh.new(); bm.from_mesh(src.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if not all(inside[v.index] for v in f.verts)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(src.data); bm.free()
    return src


SKIRTED = ('skirt', 'apron', 'mailskirt', 'coatskirt')   # cut from the skirt helper, not the body


def skin_to(obj, rig, weights):
    """Vertex groups from a per-vertex {bone: weight} and an armature modifier on rig."""
    for v, w in zip(obj.data.vertices, weights):
        for bone, x in w.items():
            g = obj.vertex_groups.get(bone) or obj.vertex_groups.new(name=bone)
            g.add([v.index], x, 'REPLACE')
    obj.modifiers.new('Armature', 'ARMATURE').object = rig


FACE_BONES = ('jaw', 'lid_upper_l', 'lid_upper_r', 'brow_l', 'brow_r')


def joint_positions(body):
    """World position of each of MPFB's joint markers (the 'joint-*' helper cubes' centres) on the baked body."""
    names = {g.index: g.name for g in body.vertex_groups if g.name.startswith('joint-')}
    sums = {}
    for v in body.data.vertices:
        for e in v.groups:
            if e.group in names and e.weight > .5:
                n = names[e.group]; c = body.matrix_world @ v.co
                s, k = sums.get(n, (Vector(), 0)); sums[n] = (s + c, k + 1)
    return {n: s / k for n, (s, k) in sums.items()}


def expression_offsets(body):
    """How far each vertex is moved by the expressions baked into a face (the 'expr:' targets), before they are baked."""
    keys = body.data.shape_keys
    out = {}
    for k in keys.key_blocks if keys else ():
        if not k.name.startswith('expr:') or not k.value: continue
        base = k.relative_key.data
        for i, (a, b) in enumerate(zip(k.data, base)):
            d = (a.co - b.co) * k.value
            if d.length_squared > 1e-14: out[i] = out.get(i, Vector()) + d
    return out


def add_face_rig(info, parts, joints=None, moved=None):
    """Face bones for speech (docs/NPC-VOICE-PLAN.md phase 1), placed from this
    body's own landmarks and skinned on its face with distance falloff:
      jaw            hinge in front of the ears, tail at the chin: opens the mouth
      lid_upper_l/r  at each eyeball's centre: turning it down closes the upper lid (blink)
      brow_l/r       over each brow: lifted for emphasis
    The bones only exist on NPCs with `face` (the shared skeleton gains them on
    import; the other humans and the motion-capture clips don't carry them and
    are unaffected). Weights go on the body before the clothing is cut from it,
    so the beard (skinned from the face) follows the jaw too; the brows' and
    lashes' card meshes are re-skinned from the face.
    `moved` (2026-12-31): the expressions' offsets. The mouth is split into upper and lower lip on the face without
    them: on a pressed or grinning mouth the lip line was found on the wrong side of a lip (the centaur's lips stayed
    shut as his jaw opened, the satyr's and the gnome's upper lips tore)."""
    rig, body = info.rig, info.obj
    nose, chin, head_y = face_marks(info)
    calm = [c - moved[i] if moved and i in moved else c for i, c in enumerate(info.co)]
    eyes = parts['Eyes']
    ev = [eyes.matrix_world @ v.co for v in eyes.data.vertices]
    left = 1. if info.shoulder.x > 0 else -1.          # which side of x is his left (Unreal names)
    centre = {}
    for side in (1, -1):
        pts = [c for c in ev if c.x * side > 0]
        centre['l' if side == left else 'r'] = sum(pts, Vector()) / len(pts)
    head_pts = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD]
    side_pts = [c for c in head_pts if abs(c.z - info.eye_z) < .03]
    ear_x = max(abs(c.x) for c in side_pts)
    ear_y = min(c.y for c in side_pts if abs(c.x) > ear_x - .012)      # front of the ear
    joints = joints or {}
    # The mouth, from SourceAssets/NPCs/lip_split.json (Tools/make_lip_split.py): from MakeHuman's own open mouth, on
    # the base mesh whose vertices everyone here shares: which lip each vertex belongs to, and which lie where they meet.
    # (2026-12-31: found on each face by its shape, single vertices fell on the wrong side and hung a flap of skin across
    # the open mouth, and pressed or full lips could stay shut.) MPFB's joint-mouth sits above the lips and joint-jaw is
    # the chin's tip, so neither is used. The hinge is in front of the ears.
    smooth = lambda x: x * x * (3 - 2 * x)
    clamp = lambda x: min(1., max(0., x))
    table = json.loads(LIP_SPLIT.read_text(encoding='utf-8'))
    lower = {int(i): w for i, w in table['jaw'].items()}
    contact = sorted((abs(calm[i].x), calm[i].z) for i in table['meet'])   # (|x|, z), from the middle out to the corners
    # A smooth line through them, z = a + b x^2 (least squares): lips curve down to the corners, they don't zig-zag.
    n = len(contact); sx = sum(x * x for x, _ in contact); sxx = sum(x ** 4 for x, _ in contact)
    sz = sum(z for _, z in contact); sxz = sum(x * x * z for x, z in contact)
    fit_b = (n * sxz - sx * sz) / (n * sxx - sx * sx)
    fit_a = (sz - fit_b * sx) / n
    def lip_line(ax):
        return fit_a + fit_b * min(ax, contact[-1][0]) ** 2
    hinge = Vector((0., ear_y + .004, info.eye_z - .05))
    brow = {k: Vector((c.x * 1.05, c.y - .006, info.brow_z + .006)) for k, c in centre.items()}
    # Bones (rig space).
    to_rig = rig.matrix_world.inverted()
    activate(rig); bpy.ops.object.mode_set(mode='EDIT')
    eb = rig.data.edit_bones
    def bone(name, head, tail):
        b = eb.new(name); b.head = to_rig @ head; b.tail = to_rig @ tail; b.parent = eb['head']; b.use_deform = True; b.use_connect = False
    bone('jaw', hinge, Vector((0., chin.y + .01, chin.z + .01)))
    for k, c in centre.items():
        bone(f'lid_upper_{k}', c, c + Vector((0., -.02, 0.)))
        bone(f'brow_{k}', brow[k], brow[k] + Vector((0., -.02, 0.)))
    bpy.ops.object.mode_set(mode='OBJECT')
    # Weights on the body, each taken from what the vertex had (head/neck).
    def weight(c, i):
        if info.bone[i] not in (Body.HEAD, Body.NECK): return {}
        out = {}
        # Jaw: below the lip line, in front of the hinge, fading out down the throat.
        posed, c = c, calm[i]
        if c.y < hinge.y - .01 and info.bone[i] == Body.HEAD:   # never the neck: collars are cut from it and would tear
            # Sharp across the lips (they part there), widening smoothly past the corners so the cheeks stretch, not tear.
            line = lip_line(abs(c.x))
            corner = contact[-1][0]
            # Toward the corners the lips hardly part: a soft blend there, widening on into the cheeks.
            soft = .003 + .009 * smooth(clamp((abs(c.x) - .55 * corner) / (.5 * corner))) + .006 * smooth(clamp((abs(c.x) - corner) / .02)) if c.y < nose.y + .03 else .015
            split = smooth(clamp((line - c.z) / soft + .5))
            if i in lower: split += (lower[i] - split) * (1. - smooth(clamp((abs(c.x) - .8 * corner) / (.3 * corner))))
            w = split * smooth(clamp((hinge.y - .01 - c.y) / .03)) * smooth(clamp((c.z - (chin.z - .045)) / .03))
            if w > 0: out['jaw'] = w
        c = posed
        for k, ec in centre.items():
            d = (c - ec).length
            # The upper lid: over the eyeball, above its centre.
            w = smooth(clamp((.0185 - d) / .005)) * smooth(clamp((c.z - ec.z + .001) / .004)) * smooth(clamp((info.brow_z - .004 - c.z) / .006)) * (1. if c.y < ec.y + .004 else 0.)
            if w > 0: out[f'lid_upper_{k}'] = w
            # The brow: around it, never up under the helmet's rim.
            d = (c - brow[k]).length
            w = smooth(clamp((.026 - d) / .014)) * smooth(clamp((brow[k].z + .012 - c.z) / .006)) * (1. if c.y < ec.y else 0.)
            if w > 0: out[f'brow_{k}'] = w
        return out
    groups = {n: body.vertex_groups.get(n) or body.vertex_groups.new(name=n) for n in FACE_BONES}
    touched = 0
    for v, c in zip(body.data.vertices, info.co):
        w = weight(c, v.index)
        if not w: continue
        total = min(1., sum(w.values()))
        for e in v.groups: e.weight *= 1 - total
        for n, x in w.items(): groups[n].add([v.index], x * (1. if total <= 1 else 1. / sum(w.values())), 'REPLACE')
        touched += 1
    # The brow and lash cards follow the skin under them.
    for kind in ('Eyebrows', 'Eyelashes'):
        obj = parts.get(kind)
        if not obj: continue
        for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
        activate(obj)
        dt = obj.modifiers.new('Weights', 'DATA_TRANSFER'); dt.object = body
        dt.use_vert_data = True; dt.data_types_verts = {'VGROUP_WEIGHTS'}; dt.vert_mapping = 'NEAREST'
        dt.layers_vgroup_select_src = 'ALL'; dt.layers_vgroup_select_dst = 'NAME'
        bpy.ops.object.datalayout_transfer(modifier=dt.name); bpy.ops.object.modifier_apply(modifier=dt.name)
        bpy.ops.object.modifier_move_to_index(modifier=next(m.name for m in obj.modifiers if m.type == 'ARMATURE'), index=len(obj.modifiers) - 1)
        if kind == 'Eyebrows':   # the brow hair goes with the brow, never down with a blink
            for k in centre:
                lid, brow_g = obj.vertex_groups.get(f'lid_upper_{k}'), obj.vertex_groups.get(f'brow_{k}') or obj.vertex_groups.new(name=f'brow_{k}')
                if not lid: continue
                for v in obj.data.vertices:
                    w = next((e.weight for e in v.groups if e.group == lid.index), 0.)
                    if w <= 0: continue
                    b = next((e.weight for e in v.groups if e.group == brow_g.index), 0.)
                    brow_g.add([v.index], w + b, 'REPLACE'); lid.remove([v.index])
    # Teeth and tongue: the upper teeth on the head, the lower teeth and the tongue on the jaw. The teeth are
    # split by their pieces (MakeHuman's arches are separate islands), above or below the pieces' middle.
    for kind in ('Teeth', 'Tongue'):
        obj = parts.get(kind)
        if not obj: continue
        activate(obj)   # only glimpsed in an open mouth: a third of MakeHuman's high-poly teeth is plenty
        dec = obj.modifiers.new('Light', 'DECIMATE'); dec.ratio = .35
        bpy.ops.object.modifier_move_to_index(modifier=dec.name, index=0); bpy.ops.object.modifier_apply(modifier=dec.name)
        for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
        head_g, jaw_g = obj.vertex_groups.new(name='head'), obj.vertex_groups.new(name='jaw')
        bm = bmesh.new(); bm.from_mesh(obj.data); bm.verts.ensure_lookup_table()
        islands, seen = [], set()
        for v in bm.verts:
            if v.index in seen: continue
            stack, isl = [v], []
            seen.add(v.index)
            while stack:
                u = stack.pop(); isl.append(u.index)
                for e in u.link_edges:
                    w = e.other_vert(u)
                    if w.index not in seen: seen.add(w.index); stack.append(w)
            islands.append(isl)
        bm.free()
        cs = [sum((obj.matrix_world @ obj.data.vertices[i].co for i in isl), Vector()) / len(isl) for isl in islands]
        # Upper and lower: either side of the bite, a plane z = a + b*y fitted through every piece's centre
        # (the arches lie symmetrically about it; it tilts front to back, so height alone won't do).
        n = len(cs); sy = sum(c.y for c in cs); sz = sum(c.z for c in cs)
        syy = sum(c.y * c.y for c in cs); syz = sum(c.y * c.z for c in cs)
        den = n * syy - sy * sy
        b = (n * syz - sy * sz) / den if abs(den) > 1e-12 else 0.
        a = (sz - b * sy) / n
        zs = [c.z - (a + b * c.y) for c in cs]
        split = 0.
        lower = 0
        for isl, z in zip(islands, zs):
            on_jaw = kind == 'Tongue' or z < split
            (jaw_g if on_jaw else head_g).add(isl, 1., 'REPLACE'); lower += on_jaw
        if not any(m.type == 'ARMATURE' for m in obj.modifiers): obj.modifiers.new('Armature', 'ARMATURE').object = rig
        print('CHUCK_MOUTH_PARTS', kind, f'islands={len(islands)}', f'on_jaw={lower}', f'nearest_bite_mm={min(abs(z) for z in zs) * 1000:.1f}' if kind == 'Teeth' else '')
    print('CHUCK_FACE_RIG', f'bones={len(FACE_BONES)}', f'skinned_verts={touched}', f'mouth_z={fit_a:.3f}', f'lip_line_points={len(contact)}', f'hinge={tuple(round(x, 3) for x in hinge)}')


def skin_from_body(obj, info, below=None):
    """The body's own skin weights onto obj (nearest surface), so it moves exactly
    with the face under it; `below` = (z, fade, toward) eases vertices under z onto
    one bone (a beard's hang resting on the chest)."""
    activate(obj)
    dt = obj.modifiers.new('Weights', 'DATA_TRANSFER'); dt.object = info.obj
    dt.use_vert_data = True; dt.data_types_verts = {'VGROUP_WEIGHTS'}; dt.vert_mapping = 'POLYINTERP_NEAREST'
    dt.layers_vgroup_select_src = 'ALL'; dt.layers_vgroup_select_dst = 'NAME'
    bpy.ops.object.datalayout_transfer(modifier=dt.name); bpy.ops.object.modifier_apply(modifier=dt.name)
    if below:
        z0, fade, bone = below
        g = obj.vertex_groups.get(bone) or obj.vertex_groups.new(name=bone)
        jaw = obj.vertex_groups.get('jaw')
        for v in obj.data.vertices:
            t = min(1., max(0., (z0 - v.co.z) / fade))
            if t <= 0: continue
            # The jaw keeps its hold further down (the beard under the mouth opens with it); the rest goes to the chest.
            tj = min(1., max(0., (z0 - .035 - v.co.z) / (fade + .08)))
            for e in v.groups:
                if e.group != g.index: e.weight *= 1 - (tj if jaw and e.group == jaw.index else t)
            g.add([v.index], max(0., 1. - sum(e.weight for e in v.groups if e.group != g.index)), 'REPLACE')
    obj.modifiers.new('Armature', 'ARMATURE').object = info.rig


def face_marks(info):
    """Nose tip, chin and the head's front-to-back middle, from the head's own vertices."""
    head = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD]
    mid = [c for c in head if abs(c.x) < .008]
    nose = min((c for c in mid if info.eye_z - .065 < c.z < info.eye_z - .015), key=lambda c: c.y)
    chin = min((c for c in mid if c.y < nose.y + .06), key=lambda c: c.z)
    back = max(c.y for c in head)
    return nose, chin, (nose.y + back) / 2


class Mouth:
    """The lips' outline, from MPFB's 'lips' group (its outer, forward-facing
    surface): half-width to the corners, top of the upper lip, bottom of the
    lower, the lips' front. `gap(p, grow)` < 1 inside the opening a beard keeps
    clear (user 2026-10-28: "for ones with beards i want to see mouths through
    beards"): the lips, a hair's breadth over the upper lip's border (the
    moustache sits on it), a bare band under the lower lip, wider at its corners."""
    UP, DOWN, SIDE = .0015, .0045, .004

    def __init__(self, info):
        nose, chin, _ = face_marks(info)
        body = info.obj
        g = body.vertex_groups.get('lips')
        pts = []
        if g:
            for v in body.data.vertices:
                if v.normal.y < -.25 and any(e.group == g.index and e.weight > .5 for e in v.groups):
                    pts.append(info.co[v.index])
        if len(pts) < 8:   # no group: estimated from the nose and chin
            z = nose.z - .3 * (nose.z - chin.z)
            self.cx, self.top, self.bottom, self.y = .024, z + .009, z - .011, nose.y + .02
        else:
            self.cx = max(abs(c.x) for c in pts)
            mid = [c for c in pts if abs(c.x) < .006]
            self.top = max(c.z for c in mid); self.bottom = min(c.z for c in mid)
            self.y = min(c.y for c in pts)
        self.mid = (self.top + self.bottom) / 2

    def gap(self, p, grow=0.):
        hx = self.cx + self.SIDE + grow
        dz = p.z - self.mid
        hz = (self.top - self.mid + self.UP if dz > 0 else self.mid - self.bottom + self.DOWN) + grow
        # The bare band under the lower lip narrows downward (a chin, not a box).
        if dz < 0: hx *= 1 - .3 * min(1., -dz / max(1e-4, hz))
        return math.sqrt((p.x / hx) ** 2 + (dz / hz) ** 2)

    def in_front(self, p):
        return p.y < self.y + .03


def nasal_guard(info, material):
    """A helmet's nasal: a tapering iron bar from the brow rim down over the nose."""
    nose, _, _ = face_marks(info)
    top_z, bot_z = info.brow_z + .03, nose.z + .006
    mid = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD and abs(c.x) < .008]
    front = lambda z: min(c.y for c in mid if abs(c.z - z) < .008)   # the face's front at that height
    bm = bmesh.new()
    rings = []
    for z, half, y in ((top_z, .01, front(top_z) - .022), (bot_z + .015, .008, nose.y - .006), (bot_z, .006, nose.y - .006)):
        rings.append([bm.verts.new((x, y + dy, z)) for x, dy in ((-half, 0), (half, 0), (half, .005), (-half, .005))])
    for a, b in zip(rings, rings[1:]):
        for k in range(4): bm.faces.new((a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]))
    bm.faces.new(list(reversed(rings[0]))); bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new('nasal'); bm.to_mesh(me); bm.free()
    obj = bpy.data.objects.new('nasal', me); bpy.context.collection.objects.link(obj)
    obj.data.materials.append(material)
    skin_from_body(obj, info)
    box_uv(obj, 60.)
    return obj


def make_tricorn(info, opts, material, trim_material=None):
    """A pirate's tricorn (2026-11-02, docs/SHIP.md): a felt crown fitted to the head, sitting at the
    brow in front and lower behind, and a brim cocked up on three sides into a triangle with a point
    over the face and two behind. Each side folds up almost against the crown; the corners stay out
    and only a little up, so the face shows under the front point from any side (Phase 7: a turned
    head never hides the face). Rigid on the head. A braid edging along the brim with `trim_material`."""
    head = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD]
    _, _, mid_y = face_marks(info)
    centre = Vector((0., mid_y, 0.))
    N = 48
    lift = opts.get('lift', .02)
    def seat(a):   # the crown's foot at angle a (0 = front, -Y): just over the brow in front, lower behind
        back = (1. - math.cos(a)) * .5
        return info.brow_z + lift - opts.get('tilt', .035) * back
    ring = []
    for k in range(N):
        a = 2 * math.pi * k / N
        d = Vector((math.sin(a), -math.cos(a), 0.))
        z = seat(a)
        near = [c for c in head if abs(c.z - z) < .012]
        r = max(((c - centre).dot(d) for c in near), default=.09) + opts.get('ease', .012)
        ring.append((d, z, r))
    H = opts.get('crown', .09)
    bm = bmesh.new()
    rows = []
    # The brim, from its edge in to the crown's foot: at each angle a cocked width and fold.
    corners = opts.get('corners', (0., 2 * math.pi / 3, 4 * math.pi / 3))
    def corner(a):   # 1 at a corner, 0 midway between
        return max(((1 + math.cos(3 * (a - corners[0]))) * .5) ** 4, 0.)
    brim_rows = 5
    for j in range(brim_rows, -1, -1):
        s = j / brim_rows
        row = []
        for k, (d, z, r) in enumerate(ring):
            a = 2 * math.pi * k / N
            c = corner(a)
            w = opts.get('brim', .066) + opts.get('point', .056) * c
            fold = math.radians(84. - 64. * c)           # sides stand up, corners stay out
            dip = -.012 * c * (1. if math.cos(a) > .5 else .4)   # the front point a touch down
            out = w * s * math.cos(fold * min(1., s * 1.6))
            up = w * s * math.sin(fold * min(1., s * 1.6)) + dip * s
            row.append(centre + d * (r + out) + Vector((0, 0, z + up)))
        rows.append(row)
    # The crown: straight up, then rounded over to a low dome.
    for j in range(1, 9):
        u = j / 8
        rs = 1. if u < .7 else math.cos((u - .7) / .3 * math.pi * .5) * .95 + .05
        row = [centre + d * (r * (1. - .05 * u) * rs) + Vector((0, 0, z + H * min(u, .7) / .7 * .85 + (H * .15 * math.sin((u - .7) / .3 * math.pi * .5) if u > .7 else 0.)))
               for d, z, r in ring]
        rows.append(row)
    vs = [[bm.verts.new(p) for p in row] for row in rows]
    for a, b in zip(vs, vs[1:]):
        for k in range(N): bm.faces.new((a[k], a[(k + 1) % N], b[(k + 1) % N], b[k]))
    top = bm.verts.new(sum(rows[-1], Vector()) / N + Vector((0, 0, .004)))
    for k in range(N): bm.faces.new((vs[-1][k], vs[-1][(k + 1) % N], top))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    obj = new_object('tricorn_hat', bm)
    for p in obj.data.polygons: p.use_smooth = True
    obj.data.materials.append(material)
    activate(obj)
    so = obj.modifiers.new('Felt', 'SOLIDIFY'); so.thickness = .004; so.offset = 0.
    bpy.ops.object.modifier_apply(modifier=so.name)
    box_uv(obj, TILE_CM.get(opts.get('fabric', 'caban'), 50.))
    for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
    obj.vertex_groups.new(name='head').add([v.index for v in obj.data.vertices], 1., 'REPLACE')
    obj.modifiers.new('Armature', 'ARMATURE').object = info.rig
    made = [obj]
    if trim_material is not None:
        tb = bmesh.new()
        edge = rows[0] + [rows[0][0]]
        tube(tb, edge, [opts.get('trim_r', .0035)] * len(edge), sides=6)
        trim = new_object('tricorn_hat_trim', tb)
        for p in trim.data.polygons: p.use_smooth = True
        trim.data.materials.append(trim_material); box_uv(trim, 20.)
        trim.vertex_groups.new(name='head').add([v.index for v in trim.data.vertices], 1., 'REPLACE')
        trim.modifiers.new('Armature', 'ARMATURE').object = info.rig
        made.append(trim)
    return made


def make_uniform_cap(info, opts, material, visor_material, badge_material=None):
    """(2026-12-13) The city's caps, rigid on the head: `style` 'peaked' (a police officer's: an upright band, a crown
    flaring out over it higher in front, flat on top, a short glossy peak and a badge) or 'ball' (Animal Control's: a
    low round crown and a longer, gently curved bill). Seated at the brow in front, a little lower behind."""
    peaked = opts.get('style', 'peaked') == 'peaked'
    head = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD]
    _, _, mid_y = face_marks(info)
    centre = Vector((0., mid_y, 0.))
    N = 48
    ring = []
    for k in range(N):
        a = 2 * math.pi * k / N
        d = Vector((math.sin(a), -math.cos(a), 0.))
        z = info.brow_z + opts.get('lift', .018) - opts.get('tilt', .03) * (1. - math.cos(a)) * .5
        # (clear of the skull anywhere the crown passes, not only at its foot)
        near = [c for c in head if -.01 < c.z - z < .05 and (c - centre).to_2d().length > 1e-4 and (c - centre).to_2d().normalized().dot(d.to_2d()) > .97]
        r = max(((c - centre).dot(d) for c in near), default=.09) + opts.get('ease', .01)
        ring.append((d, z, r))
    for _ in range(3):   # (the ears' bumps eased out of the band)
        ring = [(d, z, max(r, (ring[k - 1][2] + r + ring[(k + 1) % N][2]) / 3)) for k, (d, z, r) in enumerate(ring)]
    if peaked: prof = [(0., 0.), (.002, .018), (.002, .04), (.006, .046), (.026, .066), (.036, .078), (.036, .084), (.028, .089), (-.02, .093)]
    else:      prof = [(0., 0.), (.001, .02), (-.001, .04), (-.008, .06), (-.02, .078), (-.04, .092), (-.062, .1)]
    top_z = max(c.z for c in head)
    need = max(0., top_z + .006 - (info.brow_z + opts.get('lift', .018) - opts.get('tilt', .03) + prof[-1][1]))   # over the crown of the head
    k_up = 1. + need / prof[-1][1]
    bm = bmesh.new(); rows = []
    for out, up in prof:
        row = []
        for k, (d, z, r) in enumerate(ring):
            front = max(0., math.cos(2 * math.pi * k / N))
            u = up * k_up + (.014 * front * min(1., max(0., up - .046) / .03) if peaked else 0.)
            row.append(centre + d * max(.01, r + out) + Vector((0, 0, z + u)))
        rows.append(row)
    vs = [[bm.verts.new(p) for p in row] for row in rows]
    for a, b in zip(vs, vs[1:]):
        for k in range(N): bm.faces.new((a[k], a[(k + 1) % N], b[(k + 1) % N], b[k]))
    top = bm.verts.new(sum(rows[-1], Vector()) / N + Vector((0, 0, .002 if peaked else .006)))
    for k in range(N): bm.faces.new((vs[-1][k], vs[-1][(k + 1) % N], top))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    made = []
    def finish(obj, mat, thick=0.):
        for p in obj.data.polygons: p.use_smooth = True
        obj.data.materials.append(mat)
        if thick:
            activate(obj); so = obj.modifiers.new('Thick', 'SOLIDIFY'); so.thickness = thick; so.offset = 0.
            bpy.ops.object.modifier_apply(modifier=so.name)
        box_uv(obj, 30.)
        for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
        obj.vertex_groups.new(name='head').add([v.index for v in obj.data.vertices], 1., 'REPLACE')
        obj.modifiers.new('Armature', 'ARMATURE').object = info.rig
        made.append(obj)
    finish(new_object('uniform_hat', bm), material, .003)
    # the peak: out from the band's foot over the brow, longest in front, drooping
    vb = bmesh.new(); M, R = 24, 6; grid = []
    span = math.radians(opts.get('span', 62.)); long = opts.get('visor', .052 if peaked else .07); droop = opts.get('droop', 30. if peaked else 14.)
    for i in range(M + 1):
        a = -span + 2 * span * i / M; w = math.cos(a / span * math.pi * .5)
        kf = (a / (2 * math.pi) * N) % N; k0 = int(kf) % N; t = kf - int(kf)
        d = Vector((math.sin(a), -math.cos(a), 0.)); z = ring[k0][1] * (1 - t) + ring[(k0 + 1) % N][1] * t; r = ring[k0][2] * (1 - t) + ring[(k0 + 1) % N][2] * t
        fwd = (d + Vector((0, -.9, 0))).normalized()
        row = []
        for j in range(R + 1):
            q = j / R * long * (w ** .55 if w > 0 else 0.)
            row.append(vb.verts.new(centre + d * (r + .001) + fwd * q * math.cos(math.radians(droop)) + Vector((0, 0, z + .006 - q * math.sin(math.radians(droop)) - (0. if peaked else .012 * (1. - w) * j / R)))))
        grid.append(row)
    for i in range(M):
        for j in range(R):
            vb.faces.new((grid[i][j], grid[i + 1][j], grid[i + 1][j + 1], grid[i][j + 1]))
    bmesh.ops.remove_doubles(vb, verts=vb.verts, dist=.0004)
    bmesh.ops.recalc_face_normals(vb, faces=vb.faces)
    finish(new_object('uniform_hat_visor', vb), visor_material, .0035)
    if badge_material is not None:
        bb = bmesh.new(); d, z, r = ring[0]
        c = centre + d * (r + .016) + Vector((0, 0, z + .052 * k_up))
        rim = [(0., .02), (.013, .013), (.017, .002), (.012, -.012), (0., -.02), (-.012, -.012), (-.017, .002), (-.013, .013)]
        f = [bb.verts.new(c + Vector((x, -.005 - .006 * max(0., y) / .02, y))) for x, y in rim]
        b = [bb.verts.new(c + Vector((x, .012, y))) for x, y in rim]
        bb.faces.new(f); bb.faces.new(list(reversed(b)))
        for k in range(8): bb.faces.new((f[k], b[k], b[(k + 1) % 8], f[(k + 1) % 8]))
        bmesh.ops.recalc_face_normals(bb, faces=bb.faces)
        finish(new_object('uniform_hat_badge', bb), badge_material)
    return made


def tube(bm, centres, radii, sides=10):
    """Capped rings along a path (each perpendicular to it)."""
    loops = []
    for i, (p, r) in enumerate(zip(centres, radii)):
        d = (centres[min(i + 1, len(centres) - 1)] - centres[max(i - 1, 0)]).normalized()
        side = d.cross(Vector((0, 0, 1)))
        if side.length < 1e-4: side = Vector((1, 0, 0))
        side.normalize(); up = side.cross(d).normalized()
        loops.append([bm.verts.new(p + (side * math.cos(2 * math.pi * k / sides) + up * math.sin(2 * math.pi * k / sides)) * r) for k in range(sides)])
    for a, b in zip(loops, loops[1:]):
        for k in range(sides): bm.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    bm.faces.new(list(reversed(loops[0]))); bm.faces.new(loops[-1])


def voxel_merge(obj, size, smooth=0):
    activate(obj)
    rm = obj.modifiers.new('Merge', 'REMESH'); rm.mode = 'VOXEL'; rm.voxel_size = size
    if smooth:
        sm = obj.modifiers.new('Round', 'SMOOTH'); sm.factor = .7; sm.iterations = smooth
    for m in list(obj.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)


def new_object(name, bm):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    obj = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(obj)
    return obj


LOCKS = 8   # columns in Textures/beard_locks.png (Tools/build_beard_textures.py)


def lock_uv(rnd):
    """A strand card's U span: exactly one lock of beard_locks.png, so the card's
    outline is the lock's tapered clump, not its own rectangle."""
    k = rnd.randrange(LOCKS)
    return k / LOCKS + .002, (k + 1) / LOCKS - .002


def sideburns(info, cheek_z, spec):
    """Points (and blob sizes) for sideburns: the side of the face in front of
    each ear, from the cheek line up to `sideburn_tuck` above the helmet's rim
    (so they run up under it), thinning toward the top."""
    out = []
    head = [i for i in range(len(info.co)) if info.bone[i] == Body.HEAD]
    for sx in (-1, 1):
        side = [i for i in head if info.co[i].x * sx > 0 and abs(info.co[i].z - info.eye_z) < .03]
        if not side: continue
        ear_x = max(abs(info.co[i].x) for i in side)
        ear_front = min(info.co[i].y for i in side if abs(info.co[i].x) > ear_x - .012)
        width = spec.get('sideburn_width', .035)
        helmet = next((it for it in spec.get('_outfit', []) if it['piece'] == 'helmet'), None)
        for i in head:
            c = info.co[i]
            if c.x * sx <= .045 or not (ear_front - width < c.y < ear_front + .004) or c.z < cheek_z - .015: continue
            if helmet:
                rim = -info.edge_margin(i, 'helmet', helmet)    # metres below the rim (negative: under the helmet)
                if rim < -spec.get('sideburn_tuck', .012): continue
            elif c.z > info.eye_z + .02: continue
            up = min(1., max(0., (c.z - cheek_z) / max(.01, info.eye_z + .03 - cheek_z)))
            if spec.get('bushy'): out.append((c, .01 - .004 * up)); continue
            # Close to the skin, thinning up the temple and back toward the ear, so it has no slab edge.
            back = min(1., max(.3, (ear_front + .004 - c.y) / .016))
            out.append((c, (.0075 - .0045 * up) * back))
    return out


def make_beard(info, spec, slots):
    """A full beard (MakeHuman has none): one mass over the jaw, cheeks and upper
    lip, hanging `length` down the chest (`clear` of the armour on it), a
    moustache and two braids ending in brass rings, voxel-merged into one smooth
    body with clumped strands, then loose strand cards over it for a frayed edge.
    Skinned to the head, easing onto the chest toward the tip so it rests there
    as he looks about. Slots Beard and BeardStrands (card material, tinted) and
    BeardRing."""
    import random
    rnd = random.Random(7)
    nose, chin, head_y = face_marks(info)
    L, W = spec.get('length', .26), spec.get('width', .085)
    bushy = spec.get('bushy', False)   # the dwarf: a full, bushy beard resting on his breastplate
    clear = spec.get('clear', .05)
    torso = [c for i, c in enumerate(info.co) if info.bone[i] in Body.TORSO | {Body.NECK} and abs(c.x) < .06]
    def chest_front(z):
        near = [c.y for c in torso if abs(c.z - z) < .02]
        return min(near) if near else chin.y + .06
    mouth = Mouth(info)
    # The face's front at (x, z): the outer skin, not the mouth's inside behind it.
    face_pts = [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD and c.y < head_y]
    face_kd = kdtree.KDTree(len(face_pts))
    for k, c in enumerate(face_pts): face_kd.insert((c.x, 0., c.z), k)
    face_kd.balance()
    def front_y(x, z):
        near = face_kd.find_range((x, 0., z), .006) or [face_kd.find((x, 0., z))]
        return min(face_pts[k].y for _, k, _ in near)
    bm = bmesh.new()
    # 1. The jaw: face below the cheekbones, in front of the ears, clear of the nose: a blob per vertex, united by the remesh.
    cheek_z = info.eye_z - spec.get('cheek', .045)
    # (`jaw_x`, Zephyros 2026-12-07: only the chin's middle grows it, a long thin wisp of a beard; `moustache` false: none)
    jaw_x = spec.get('jaw_x', 1.)
    jaw = [c for i, c in enumerate(info.co) if info.bone[i] in (Body.HEAD, Body.NECK) and c.z < cheek_z and c.y < head_y - .005
           and c.z > chin.z - .05 and not (abs(c.x) < .03 and c.z > nose.z - .016) and abs(c.x) < jaw_x]
    # The upper lip's skin, from under the nose down to the lip: the moustache grows there.
    if spec.get('moustache', True):
        jaw += [c for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD and abs(c.x) < .03 and mouth.top < c.z < nose.z - .008
                and c.y < mouth.y + .02 and mouth.gap(c) > 1]
    for c in jaw:
        n = Vector((c.x, c.y - head_y, 0)).normalized()
        depth = (.011 + .022 * min(1., max(0., (cheek_z - c.z) / .05))) if bushy else (.004 + .019 * min(1., max(0., (cheek_z - c.z) / .06)) ** 1.3)
        # Clear of the mouth: the hair round it is short, and none grows on the lips.
        g = mouth.gap(c, depth)
        if mouth.in_front(c) and g < 1: continue
        if mouth.in_front(c) and g < 1.3 and c.z < mouth.mid: depth *= .6 + .4 * (g - 1) / .3
        # Under the lower lip the hair starts short and thickens down the chin, so from below (Chuck's
        # eye-line) the lip isn't hidden behind a shelf of beard.
        if mouth.in_front(c) and c.z < mouth.mid and abs(c.x) < mouth.cx + Mouth.SIDE + .015:
            depth = min(depth, .005 + .45 * max(0., mouth.bottom - Mouth.DOWN - c.z))
        bmesh.ops.create_icosphere(bm, subdivisions=1, radius=depth, matrix=Matrix.Translation(c + n * depth * (.55 if bushy else .3)))
    # Sideburns: a band in front of each ear from the jaw up under the helmet's rim (or to the temple bare-headed).
    burns = sideburns(info, cheek_z, spec) if spec.get('sideburns', True) else []
    for c, depth in burns:
        n = Vector((c.x, (c.y - head_y) * .5, 0)).normalized()
        bmesh.ops.create_icosphere(bm, subdivisions=1, radius=depth, matrix=Matrix.Translation(c + n * depth * (.55 if bushy else .25)))
    # 2. The hang. Bushy: one broad rounded mass from the jaw, its back lying on the
    # breastplate (`clear` = the armour's outer face) all the way down, full and
    # deep through the middle, rounding off to a blunt bottom; no gap behind it to
    # show it bend. Otherwise a rounded spade down the chest, narrowing to the tip.
    steps = 9
    # No higher than the bare band under the lower lip (its ellipsoids are 5 and 4.5 cm tall): the mouth shows.
    cap = mouth.bottom - Mouth.DOWN - .004
    if bushy:
        D = spec.get('depth', .075)
        for k in range(13):
            t = k / 12
            z = min(chin.z + .035 - (L + .035) * t, cap - .04)
            back = min(chest_front(z) - clear, chin.y + .02)
            depth = D * (.55 + .45 * math.sin(math.pi * min(1., t / .7) * .5 + .3)) * (1 - .5 * max(0., (t - .7) / .3) ** 2)
            depth *= .3 + .7 * min(1., t / .4) ** .8   # set back at the top: the mouth sits in a notch, seen from below
            half = W * (.8 + .2 * math.sin(math.pi * min(1., t / .45) * .5)) * (1 - .55 * max(0., (t - .55) / .45) ** 1.5)
            for sx in (-1, -.5, 0, .5, 1):
                bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=1.,
                    matrix=Matrix.Translation((sx * half * .55, back - depth * .9, z)) @ Matrix.Diagonal((half * .55, depth, .05, 1.)))
    for k in range(0 if bushy else steps + 1):
        t = k / steps
        z = min(chin.z + .02 - (L + .02) * t, cap - .035)
        back = min(chest_front(z) - clear, chin.y + .03) if t > .15 else chin.y + .045
        depth = .05 * (1 - .55 * t) * (.4 + .6 * min(1., t / .35) ** .8)   # set back at the top, as the bushy hang
        half = W * (1 - .6 * t ** 1.6)
        for sx in (-1, 0, 1):
            bmesh.ops.create_uvsphere(bm, u_segments=10, v_segments=6, radius=1.,
                matrix=Matrix.Translation((sx * half * .45, back - depth, z)) @ Matrix.Diagonal((half * (.6 if sx else .75), depth, .045, 1.)))
    # 3. The moustache: along the upper lip's border, resting on it, out past the corners of the
    # mouth and drooping a little beside them, never over the lips.
    hx = mouth.cx + Mouth.SIDE
    rim = lambda x: mouth.mid + (mouth.top - mouth.mid + Mouth.UP) * math.sqrt(max(0., 1 - (x / hx) ** 2))
    # (The pirates, 2026-11-02, are "mustachioed": `moustache_size` scales it, and `moustache_droop` (m) carries its ends
    # on down beside the mouth, a walrus or horseshoe; `moustache_out` (m) sweeps them out first.)
    big = spec.get('moustache_size', 1.)
    radii = [r * big for r in (.0085, .0095, .009, .007, .0055)]
    droop, out = spec.get('moustache_droop', 0.), spec.get('moustache_out', 0.)
    for sx in ((-1, 1) if spec.get('moustache', True) else ()):
        pts = []
        for x, r in zip((.003, .45 * hx, .78 * hx, .97 * hx, hx + .007), radii):
            z = rim(min(x, .97 * hx)) + r * .9 if x < hx else mouth.mid - .004
            pts.append(Vector((sx * x, front_y(sx * x, z) - r * .45, z)))
        rr = list(radii)
        if droop > 0.:
            for k, (dx, dz, r) in enumerate(((.004 + out * .6, droop * .45, .0048 * big), (.005 + out, droop, .0036 * big))):
                x, z = hx + .007 + dx, mouth.mid - .004 - dz
                pts.append(Vector((sx * x, front_y(sx * x, z) - r * .45, z))); rr.append(r)
        curl = spec.get('moustache_curl', 0.)
        if curl > 0.:
            # A handlebar (the captain, 2026-11-02): past the corner each end sweeps out and up and curls back in
            # over itself, a spiral of `curl` radius tightening through 1.15 turns, swept a little back from the face.
            s1 = Vector((hx + .016 * big, 0., mouth.mid + .001))
            y1 = front_y(sx * (hx + .007), mouth.mid - .004) - .004 * big
            pts[-1] = Vector((sx * (hx + .006), front_y(sx * (hx + .006), mouth.mid - .002) - .004 * big, mouth.mid - .002))
            rr[-1] = .0052 * big
            pts.append(Vector((sx * s1.x, y1 - .001, s1.z))); rr.append(.0044 * big)
            n = 18
            for k in range(1, n + 1):
                t = k / n
                a = -math.pi * .5 + t * 2.3 * math.pi
                r = curl * (1. - .55 * t)
                x = s1.x + r * math.cos(a)
                z = s1.z + curl + r * math.sin(a)
                pts.append(Vector((sx * x, y1 + .35 * (x - s1.x) + .002 * t, z))); rr.append(max(.0012, .0042 * big * (1. - .72 * t)))
            HANDLEBAR_PATHS.append(([p.copy() for p in pts], list(rr)))
        tube(bm, pts, rr, 8)
    beard = new_object('beard', bm)
    voxel_merge(beard, .0055, 14)
    # Clumped strands: grooves running down, deeper toward the tip; a bushy beard
    # is tufted instead, lumps of curl a few cm across all over it.
    for v in beard.data.vertices:
        a = math.atan2(v.co.x, -(v.co.y - head_y))
        fall = min(1., max(0., (chin.z - v.co.z) / L))
        groove = math.sin(a * 46 + v.co.z * 9) * .5 + math.sin(a * 97 - v.co.z * 23 + 1.7) * .3
        if bushy:
            c = v.co
            tuft = (math.sin(c.x * 140 + c.z * 60) * math.sin(c.z * 130 - c.y * 70 + .8) + .6 * math.sin(c.x * 260 - c.y * 190 + c.z * 210)) * .5
            v.co += v.normal * (tuft * .006 + groove * .0015)
        else:
            v.co += v.normal * groove * (.0025 + .005 * fall)
    beard.data.update()
    if bushy:   # the tufts survive a lighter mesh; it was twice the other humans' budget
        activate(beard)
        dec = beard.modifiers.new('Light', 'DECIMATE'); dec.ratio = spec.get('decimate', .45)
        bpy.ops.object.modifier_apply(modifier=dec.name)
    # Whatever the remesh's rounding still carries in front of the mouth goes back behind the skin
    # there: the lips show through a clean opening in the hair.
    cleared = 0
    for v in beard.data.vertices:
        if mouth.in_front(v.co) and mouth.gap(v.co) < 1:
            v.co.y = max(v.co.y, front_y(v.co.x, v.co.z) + .004); cleared += 1
    beard.data.update()
    # Braids from the tip, each ending in a brass ring (unless `braids` is false: the tavern keeper's plain beard).
    bm, rings_bm = bmesh.new(), bmesh.new()
    tip_z = chin.z - L
    tip_back = chest_front(tip_z + .03) - clear
    length, lobes = spec.get('braid', .1), 7
    for sx in ((-1, 1) if spec.get('braids', True) else ()):
        x0, y0 = sx * W * .2, tip_back - .022
        for k in range(lobes):
            t = k / lobes
            r = .013 * (1 - .35 * t)
            bmesh.ops.create_uvsphere(bm, u_segments=8, v_segments=5, radius=1.,
                matrix=Matrix.Translation((x0 + sx * (.004 if k % 2 else -.004), y0 - .004 * t, tip_z + .025 - length * t))
                @ Matrix.Diagonal((r, r * .9, length / lobes * .75, 1.)))
        rz = tip_z + .025 - length * .92
        tube(rings_bm, [Vector((x0, y0 - .004, rz + .008)), Vector((x0, y0 - .004, rz - .008))], [.011, .011], 12)
    rings = None
    if spec.get('braids', True):
        braids = new_object('braids', bm)
        voxel_merge(braids, .003)
        bpy.ops.object.select_all(action='DESELECT'); braids.select_set(True); beard.select_set(True)
        bpy.context.view_layer.objects.active = beard; bpy.ops.object.join()
        rings = new_object('beard_rings', rings_bm)
    # 4. Strand cards. Since 2026-10-28 there are more of them, narrower, and none over the lips:
    # a card that would cross the mouth's opening stops short of it (its lock rescaled to end there).
    bm, uv_cards = bmesh.new(), []
    dense = spec.get('density', 1.6)
    thin = spec.get('thin', .72)
    count = lambda key, default: int(spec.get(key, default) * dense)
    kept = {'cards': 0, 'trimmed': 0, 'dropped': 0}
    def emit(qs, side, width, drop=False):
        """A card down the points qs (root first); stopped before the mouth's opening."""
        for k, q in enumerate(qs):
            if mouth.in_front(q) and mouth.gap(q, .002) < 1:
                if drop or k < 3: kept['dropped'] += 1; return
                qs = qs[:k]; kept['trimmed'] += 1; break
        u0, u1 = lock_uv(rnd)
        n = len(qs) - 1
        col = [(bm.verts.new(q - side * width / 2), bm.verts.new(q + side * width / 2), 1 - k / n) for k, q in enumerate(qs)]
        for a, b in zip(col, col[1:]):
            f = bm.faces.new((a[0], a[1], b[1], b[0]))
            uv_cards.append((f, ((u0, a[2]), (u1, a[2]), (u1, b[2]), (u0, b[2]))))
        kept['cards'] += 1
    pts = [(v.co.copy(), v.normal.copy()) for v in beard.data.vertices if v.co.z < chin.z + .015 and v.normal.y < .2]
    rnd.shuffle(pts)
    pts = pts[:count('cards', 110)]
    # And short tufts down the sideburns, so their edges are hair, not a rim.
    burn_top = max((c.z for c, _ in burns), default=chin.z)
    side_pts = [(v.co.copy(), v.normal.copy()) for v in beard.data.vertices
                if chin.z + .03 < v.co.z < burn_top and abs(v.co.x) > .045 and abs(v.normal.x) > .5]
    rnd.shuffle(side_pts)
    pts += [(co, n, True) for co, n in side_pts[:count('sideburn_cards', 50)]]
    # Strands lying over the whole beard, following its surface, so it reads as hair rather than a sculpted mass.
    bvh = BVHTree.FromObject(beard, bpy.context.evaluated_depsgraph_get())
    def lie(co, n, step, k_max=5, lift=.0025):
        qs, p = [], co.copy()
        for k in range(k_max):
            t = k / (k_max - 1)
            if k:
                p = p + step
                hit, normal, _, _ = bvh.find_nearest(p)
                if hit is not None: p, n = hit.copy(), normal.copy()
            qs.append(p + n * (lift + .002 * t))
        return qs
    lying = [(v.co.copy(), v.normal.copy()) for v in beard.data.vertices if v.normal.y < .3 and v.co.z < info.eye_z - .05]
    rnd.shuffle(lying)
    for co, n in lying[:count('lying_cards', 220)]:
        flat = Vector((n.x, n.y, 0))
        side = Vector((n.y, -n.x, 0)).normalized() if flat.length > .1 else Vector((1, 0, 0))
        width, length = rnd.uniform(.014, .024) * thin * spec.get('card_scale', 1.) ** .5, rnd.uniform(.035, .075) * spec.get('card_scale', 1.) ** .5
        emit(lie(co, n, Vector((0, 0, -length / 4))), side, width)
    # The moustache: short strands combed out and down from the middle of the lip, ending on its border.
    tache = [(v.co.copy(), v.normal.copy()) for v in beard.data.vertices
             if v.co.z > mouth.mid and v.normal.y < 0 and abs(v.co.x) < mouth.cx + .012 and mouth.gap(v.co) < 1.9]
    rnd.shuffle(tache)
    for co, n in tache[:count('moustache_cards', 45)]:
        sx = 1. if co.x >= 0 else -1.
        out = min(1., abs(co.x) / max(.01, mouth.cx))
        length = rnd.uniform(.012, .022) * spec.get('card_scale', 1.) ** .3
        d = Vector((sx * (.35 + .35 * out), 0, -1.)).normalized() * (length / 3)
        side = Vector((-d.z, 0, d.x)).normalized()
        emit(lie(co, n, d, 4, .0015), side, rnd.uniform(.006, .011))
    # Bushy: short tufts standing out all over (outward and a little down), so its outline is fluff, not a shell.
    if bushy:
        fluff = [(v.co.copy(), v.normal.copy()) for v in beard.data.vertices if v.normal.y < .45 and v.co.z < info.eye_z - .045]
        rnd.shuffle(fluff)
        for co, n in fluff[:count('fluff_cards', 320)]:
            out = (n * .75 - Vector((0, 0, .65))).normalized()
            side = n.cross(Vector((0, 0, 1)))
            side = side.normalized() if side.length > .1 else Vector((1, 0, 0))
            width, length = rnd.uniform(.016, .028) * thin, rnd.uniform(.025, .05)
            emit([co - n * .004 + out * length * (k / 3) - Vector((0, 0, .01 * (k / 3) ** 2)) for k in range(4)], side, width, drop=True)
    for item in pts:
        co, n = item[0], item[1]
        short = len(item) > 2
        flat = Vector((n.x, n.y, 0))
        side = Vector((n.y, -n.x, 0)).normalized() if flat.length > .1 else Vector((1, 0, 0))
        width, length = (rnd.uniform(.011, .018) * thin, rnd.uniform(.022, .04)) if short else (rnd.uniform(.016, .028) * thin * spec.get('card_scale', 1.) ** .5, rnd.uniform(.05, .12) * spec.get('card_scale', 1.))   # the gnome's trimmed beard: short, fine
        emit([co + n * (.002 + .004 * t + .01 * t * t) - Vector((0, 0, length * t)) for t in (k / 4 for k in range(5))], side, width)
    uvl = bm.loops.layers.uv.new('UVMap')
    for f, uvs in uv_cards:
        for loop, uv in zip(f.loops, uvs): loop[uvl].uv = uv
    cards = new_object('beard_strands', bm)
    # UVs on the mass: around the head's vertical axis, strands running down (8 cm across, 18 cm down per repeat).
    me = beard.data
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv = me.uv_layers.new(name='UVMap')
    for poly in me.polygons:
        for li in poly.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = (math.atan2(c.x, -(c.y - head_y)) * .09 / .08, c.z / .18)
    if rings: box_uv(rings, 60.)
    # Skin: the face's own weights under it, easing onto the chest down the hang.
    for obj, slot in ((beard, 'Beard'), (cards, 'BeardStrands')) + (((rings, 'BeardRing'),) if rings else ()):
        obj.data.materials.append(slot_material(slot))
        for p in obj.data.polygons: p.use_smooth = obj is not cards
        skin_from_body(obj, info, (chin.z + spec.get('chest_from', 0.), spec.get('chest_fade', .07), 'spine_03'))   # the hang rests on the chest, not swinging with the head
    slots['Beard'] = {'type': 'card', 'texture': 'Textures/beard_mass.png', 'tint': spec['tint']}
    slots['BeardStrands'] = {'type': 'hair', 'texture': 'Textures/beard_locks.png', 'tint': spec.get('strand_tint', spec['tint'])}
    if rings:
        ring = spec.get('ring', {'fabric': 'metal_plate_02', 'tint': [.42, .27, .09]})
        slots['BeardRing'] = {'type': 'fabric', 'fabric': ring['fabric'], 'tint': ring['tint'], 'tile_cm': TILE_CM[ring['fabric']], 'gain': fabric_gain(ring['fabric'])}
    print('CHUCK_BEARD', f'mouth_cleared={cleared}', f'mouth=({mouth.cx * 100:.1f},{(mouth.top - mouth.bottom) * 100:.1f}cm)', f'length_cm={L * 100:.0f}', f'mass_verts={len(beard.data.vertices)}', f'cards={kept["cards"]}', f'trimmed={kept["trimmed"]}', f'dropped={kept["dropped"]}')
    return [beard, cards] + ([rings] if rings else [])


BRAID_PATHS = []   # make_braid's plaits this build: (points, radii) each
HANDLEBAR_PATHS = []   # make_beard's curled moustache ends this build: (points, radii) each; a `handlebar` groom follows them


def make_braid(info, spec, top, L, r0, back_at, step):
    """make_hair's braid: three strands crossing over one another (each a
    figure of eight about the braid's line, a third of a turn apart), from the
    nape down the back, close to the head and clear of the clothes further
    down; gathered at the nape, tied off above the tuft. Returns it and the tie."""
    steps = int(L / .004)
    zs = [top - L * k / steps for k in range(steps + 1)]
    ys = [back_at(z) for z in zs]
    ys = [sum(ys[max(0, k - 6):k + 7]) / len(ys[max(0, k - 6):k + 7]) for k in range(len(ys))]   # smoothed: no steps from the mesh
    radius = lambda s: r0 * (1 - .4 * s / L)
    centres = [Vector((0, y + (.008 + (spec.get('clear', .028) - .008) * step(0., .09, top - z)) + radius(top - z), z)) for y, z in zip(ys, zs)]
    bm = bmesh.new()
    period = spec.get('braid_period', .06)
    for strand in range(3):
        pts, radii = [], []
        BRAID_PATHS.append((pts, radii))   # a groom's `braid` fills each plait with strands
        for k, c in enumerate(centres):
            s = top - c.z
            r = radius(s)
            phi = 2 * math.pi * s / (period * (1 - .3 * s / L)) + 2 * math.pi * strand / 3
            pts.append(c + Vector((.62 * r * math.sin(phi), .32 * r * math.sin(2 * phi), 0)))
            radii.append(.52 * r)
        tube(bm, pts, radii, 9)
    # Gathered at the nape, where the combed hair turns down into the braid.
    bmesh.ops.create_uvsphere(bm, u_segments=12, v_segments=8, radius=1.,
        matrix=Matrix.Translation(centres[0] + Vector((0, -.004, .006))) @ Matrix.Diagonal((r0 * 1.35, r0 * .95, r0 * 1.5, 1.)))
    tail = centres[-1]
    tube(bm, [tail + Vector((0, 0, .012)), tail - Vector((0, 0, .004))], [r0 * .5, r0 * .5], 10)   # the tie
    braid = new_object('braid', bm)
    voxel_merge(braid, .0022, 2)
    me = braid.data
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv = me.uv_layers.new(name='UVMap')
    for poly in me.polygons:
        poly.use_smooth = True
        for li in poly.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = (math.atan2(c.x, c.y - back_at(c.z)) * .02 / .08, c.z / .18)
    return braid, tail


def make_ponytail(info, spec, slots):
    """A braided tail under a headscarf (the market woman, user 2026-10-06: "a blond pony tail like
    the old lady's, but keep her cap over head"): make_braid's braid alone, no scalp cap (her
    kerchief covers the head), its gathered top just under the kerchief's back edge, then down her
    back `braid` long, tied off above a loose tuft. Slots Hair and HairStrands, as make_hair."""
    import random
    rnd = random.Random(13)
    _, _, head_y = face_marks(info)
    step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(min(1., max(0., (x - a) / (b - a))))
    torso = [c for i, c in enumerate(info.co) if info.bone[i] in Body.TORSO | {Body.NECK, Body.HEAD} and abs(c.x) < .045]
    def back_at(z):
        near = [c.y for c in torso if abs(c.z - z) < .015]
        return max(near) if near else head_y + .08
    top = info.brow_z - .1 + spec.get('under_scarf', .005)   # the kerchief's back edge (edge_margin 'kerchief'), a little under it
    L, r0 = spec.get('braid', .4), spec.get('braid_radius', .02)
    braid, tail = make_braid(info, spec, top, L, r0, back_at, step)
    bm, uv_cards = bmesh.new(), []
    for k in range(spec.get('tuft_cards', 26)):
        ang = rnd.uniform(0, 2 * math.pi)
        out = Vector((math.cos(ang), math.sin(ang) * .6, 0)) * rnd.uniform(.003, .012)
        length, width, u0 = rnd.uniform(.05, .09), rnd.uniform(.008, .014), rnd.uniform(0, .85)
        side = Vector((-math.sin(ang), math.cos(ang), 0))
        col = []
        for t in (0, .33, .66, 1.):
            q = tail + out * (1 + 1.8 * t) - Vector((0, 0, length * t))
            col.append((bm.verts.new(q - side * width / 2), bm.verts.new(q + side * width / 2), 1 - t))
        for a, b in zip(col, col[1:]):
            f = bm.faces.new((a[0], a[1], b[1], b[0]))
            uv_cards.append((f, ((u0, a[2]), (u0 + .15, a[2]), (u0 + .15, b[2]), (u0, b[2]))))
    uvl = bm.loops.layers.uv.new('UVMap')
    for f, uvs in uv_cards:
        for loop, uvv in zip(f.loops, uvs): loop[uvl].uv = uvv
    strands = new_object('hair_strands', bm)
    for obj, slot in ((braid, 'Hair'), (strands, 'HairStrands')):
        obj.data.materials.clear(); obj.data.materials.append(slot_material(slot))
        for p in obj.data.polygons: p.material_index = 0
        skin_from_body(obj, info)
    slots['Hair'] = {'type': 'card', 'texture': 'Textures/beard_mass.png', 'tint': spec['tint']}
    slots['HairStrands'] = {'type': 'card', 'texture': 'Textures/beard_strands.png', 'tint': spec.get('strand_tint', spec['tint'])}
    print('CHUCK_PONYTAIL', f'braid_cm={L * 100:.0f}', f'top_cm={top * 100:.1f}', f'cards={len(uv_cards) // 3}')
    return [braid, strands]


def front_hairline(info, c, hairline, root):
    """Height of a hairline `hairline` above the brows at the middle of the
    forehead, sweeping down to `root` (just above the ear root) at the temples."""
    side = min(1., max(0., (abs(c.x) - .03) / .04))
    top = info.brow_z + hairline
    return top - (top - root) * side


def make_hair(info, spec, slots):
    """Long hair combed straight back and braided (the old elf: MakeHuman's
    braid01 hides the ears under its cap and sweeps a fringe over one eye).
    A close cap cut from the scalp, its hairline over the forehead, passing
    above and behind each ear (her pointed ears show), down to the nape,
    grooved with combed strands; and one braid gathered at the nape, down her
    back `braid` long, tied off above a loose tuft. Strand cards over the cap
    soften it. The cap carries the scalp's own weights; the braid the nearest
    body's (the head at the nape, the spine down her back).
    Slots Hair (the beard's mass texture, tinted) and HairStrands."""
    import random
    rnd = random.Random(11)
    _, _, head_y = face_marks(info)
    clamp = lambda x: min(1., max(0., x))
    step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(clamp((x - a) / (b - a)))
    g = info.obj.vertex_groups['ears'].index
    on_ear = {v.index for v in info.obj.data.vertices if any(x.group == g and x.weight > .5 for x in v.groups)}
    ears = [info.co[i] for i in on_ear]
    ear_top = max(c.z for c in ears)
    ear_front, ear_back = min(c.y for c in ears), max(c.y for c in ears)   # Blender: the face toward -Y
    # 1. The cap: the scalp above the hairline, lifted off it (fuller over the
    # crown, thin at the hairline) and grooved front to back. Over each ear it
    # runs at the ear's root and leaves the whole ear clear (the elf's
    # pointed tips reach nearly to her crown).
    root = info.eye_z + spec.get('ear_root', .005)
    def line(c):
        front = front_hairline(info, c, spec.get('hairline', .042), root)   # down to the temples
        behind = step(ear_back + .002, ear_back + .03, c.y)
        return front * (1 - behind) + (info.neck.z + .035) * behind
    from mathutils.kdtree import KDTree
    kd = KDTree(len(ears))
    for k, c in enumerate(ears): kd.insert(c, k)
    kd.balance()
    def margin(i):
        if info.bone[i] not in (Body.HEAD, Body.NECK) or i in on_ear: return -1.
        # Combed back from round each ear, a finger's width clear of it.
        return min(info.co[i].z - line(info.co[i]), kd.find(info.co[i])[2] - spec.get('ear_clear', .014))
    cap = info.obj.copy(); cap.data = info.obj.data.copy(); cap.name = 'hair'
    bpy.context.collection.objects.link(cap)
    for m in list(cap.modifiers):
        if m.type != 'ARMATURE': cap.modifiers.remove(m)
    bm = bmesh.new(); bm.from_mesh(cap.data)
    cut_along(bm, [margin(i) for i in range(len(info.co))])
    relax_hems(bm, 12)
    bm.normal_update()
    # Strands run along meridians about an axis from the brow back and down to the nape.
    centre = Vector((0, head_y, info.eye_z + .01))
    axis = Vector((0, 1, -.75)).normalized()
    across = Vector((1, 0, 0))
    def merid(co):
        d = co - centre
        a = math.atan2(d.dot(across), d.dot(axis.cross(across)))   # round the axis
        return a, math.acos(max(-1., min(1., d.normalized().dot(axis))))
    lift = spec.get('lift', .012)
    for v in bm.verts:
        a, _ = merid(v.co)
        groove = math.sin(a * 38) * .5 + math.sin(a * 83 + 1.3) * .3
        v.co += v.normal * (lift * (.04 + .96 * step(0., .045, v.co.z - line(v.co))) + groove * .0012 * step(0., .01, v.co.z - line(v.co)))
    bm.to_mesh(cap.data); bm.free()
    activate(cap)
    sm = cap.modifiers.new('Ease', 'CORRECTIVE_SMOOTH'); sm.factor = .5; sm.iterations = 6; sm.use_only_smooth = True; sm.use_pin_boundary = True
    bpy.ops.object.modifier_move_to_index(modifier=sm.name, index=0); bpy.ops.object.modifier_apply(modifier=sm.name)
    # Thick over the head, thinning to almost nothing at the hairline: no step
    # of hair standing off the forehead like a wig's edge (user 2026-10-11).
    hem = cap.vertex_groups.new(name='HairHem')
    for v in cap.data.vertices: hem.add([v.index], step(0., .02, v.co.z - line(v.co)), 'REPLACE')
    sol = cap.modifiers.new('Hair', 'SOLIDIFY'); sol.thickness = .0025; sol.offset = 1.; sol.use_rim = True
    sol.vertex_group = hem.name; sol.thickness_vertex_group = .15
    bpy.ops.object.modifier_move_to_index(modifier=sol.name, index=0); bpy.ops.object.modifier_apply(modifier=sol.name)
    if cap.vertex_groups.get('HairHem'): cap.vertex_groups.remove(cap.vertex_groups['HairHem'])
    me = cap.data
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv = me.uv_layers.new(name='UVMap')
    for poly in me.polygons:
        poly.use_smooth = True
        for li in poly.loop_indices:
            a, t = merid(me.vertices[me.loops[li].vertex_index].co)
            uv.data[li].uv = (a * .09 / .08, t * .1 / .18)
    # 2. The braid: three strands crossing over one another (each a figure of
    # eight about the braid's line, a third of a turn apart), from the nape
    # down her back, close to the head and clear of her clothes further down.
    torso = [c for i, c in enumerate(info.co) if info.bone[i] in Body.TORSO | {Body.NECK, Body.HEAD} and abs(c.x) < .045]
    def back_at(z):
        near = [c.y for c in torso if abs(c.z - z) < .015]
        return max(near) if near else head_y + .08
    top = ear_top - .045
    L, r0 = spec.get('braid', .55), spec.get('braid_radius', .021)
    braid = None
    if L > 0:
        braid = make_braid(info, spec, top, L, r0, back_at, step)
    tail = braid[1] if braid else None
    braid = braid[0] if braid else None
    # 3. Strand cards: a loose tuft below the tie, and fine strays lying back over the cap.
    bm, uv_cards = bmesh.new(), []
    def card(points, width, u0):
        col = []
        for k, (q, side) in enumerate(points):
            t = k / (len(points) - 1)
            col.append((bm.verts.new(q - side * width / 2), bm.verts.new(q + side * width / 2), 1 - t))
        for a, b in zip(col, col[1:]):
            f = bm.faces.new((a[0], a[1], b[1], b[0]))
            uv_cards.append((f, ((u0, a[2]), (u0 + .15, a[2]), (u0 + .15, b[2]), (u0, b[2]))))
    for k in range(spec.get('tuft_cards', 26) if tail else 0):
        ang = rnd.uniform(0, 2 * math.pi)
        out = Vector((math.cos(ang), math.sin(ang) * .6, 0)) * rnd.uniform(.003, .012)
        length = rnd.uniform(.05, .09)
        side = Vector((-math.sin(ang), math.cos(ang), 0))
        card([(tail + out * (1 + 1.8 * t) - Vector((0, 0, length * t)), side) for t in (0, .33, .66, 1.)], rnd.uniform(.008, .014), rnd.uniform(0, .85))
    bvh = BVHTree.FromObject(cap, bpy.context.evaluated_depsgraph_get())
    roots = [v.co.copy() for v in cap.data.vertices if v.normal.z > -.3 and v.co.z - line(v.co) > .03 and kd.find(v.co)[2] > .03]
    rnd.shuffle(roots)
    for co in roots[:spec.get('stray_cards', 60)]:
        p, length = co.copy(), rnd.uniform(.04, .08)
        pts = []
        for k in range(4):
            hit, n, _, _ = bvh.find_nearest(p)
            if hit is None: break
            r = (hit - centre).normalized()
            ahead = (axis - r * axis.dot(r)).normalized()   # down the meridian, toward the nape
            pts.append((hit + n * (.0015 + .001 * k), n.cross(ahead).normalized()))
            p = hit + ahead * length / 3
        if len(pts) == 4 and min(kd.find(q)[2] for q, _ in pts) > .025: card(pts, rnd.uniform(.008, .014), rnd.uniform(0, .85))   # none trailing over an ear
    # Fine strands along the hairline, rooted on the skin just in front of the
    # cap's edge and lying back over it, so the edge is hair, not a hem.
    scalp = BVHTree.FromObject(info.obj, bpy.context.evaluated_depsgraph_get())
    Mb = info.obj.matrix_world; Mbi = Mb.inverted()
    hrnd = random.Random(23)   # its own stream: the strays and wild tufts stay as they were
    edge = [v.co.copy() for v in cap.data.vertices if v.normal.z > -.3 and 0. <= v.co.z - line(v.co) < .005 and kd.find(v.co)[2] > .02]
    hrnd.shuffle(edge)
    for co in edge[:spec.get('hem_cards', 90)]:
        r = (co - centre).normalized()
        ahead = (axis - r * axis.dot(r)).normalized()
        hit, n, _, _ = scalp.find_nearest(Mbi @ (co - ahead * hrnd.uniform(.003, .006)))
        if hit is None: continue
        n = (Mb.to_3x3() @ n).normalized()
        p, length, pts = Mb @ hit + n * .0008, hrnd.uniform(.012, .025), []
        pts.append((p, n.cross(ahead).normalized()))
        for k in range(1, 4):
            p = p + ahead * length / 3
            hit, n2, _, _ = bvh.find_nearest(p)
            if hit is None: break
            p = hit + n2 * (.0006 + .0006 * k)
            pts.append((p, n2.cross(ahead).normalized()))
        if len(pts) == 4: card(pts, hrnd.uniform(.004, .008), hrnd.uniform(0, .85))
    # Wild hair (the gnome's): tufts standing out from the sides and back at odd angles, none over the face or an ear.
    wild = [(v.co.copy(), v.normal.copy()) for v in cap.data.vertices
            if v.normal.y > -.35 and v.normal.z < .8 and v.co.z - line(v.co) > .004 and kd.find(v.co)[2] > .02]
    rnd.shuffle(wild)
    for co, n in wild[:spec.get('wild_cards', 0)]:
        out = (n + Vector((rnd.uniform(-.5, .5), rnd.uniform(-.1, .5), rnd.uniform(-.3, .35)))).normalized()
        side = out.cross(Vector((0, 0, 1)))
        side = side.normalized() if side.length > .1 else Vector((1, 0, 0))
        length = rnd.uniform(.025, spec.get('wild_length', .06))
        bend = Vector((0, 0, rnd.uniform(-.012, .006)))
        card([(co - n * .003 + out * length * t + bend * t * t, side) for t in (0, .33, .66, 1.)], rnd.uniform(.006, .012), rnd.uniform(0, .85))
    uvl = bm.loops.layers.uv.new('UVMap')
    for f, uvs in uv_cards:
        for loop, uvv in zip(f.loops, uvs): loop[uvl].uv = uvv
    strands = new_object('hair_strands', bm)
    parts = [(cap, 'Hair'), (strands, 'HairStrands')] + ([(braid, 'Hair')] if braid else [])
    for obj, slot in parts:
        obj.data.materials.clear(); obj.data.materials.append(slot_material(slot))
        for p in obj.data.polygons: p.material_index = 0
    for obj, _ in parts[1:]: skin_from_body(obj, info)
    slots['Hair'] = {'type': 'card', 'texture': 'Textures/beard_mass.png', 'tint': spec['tint']}
    slots['HairStrands'] = {'type': 'card', 'texture': 'Textures/beard_strands.png', 'tint': spec.get('strand_tint', spec['tint'])}
    print('CHUCK_HAIR', f'braid_cm={L * 100:.0f}', f'ear_top_cm={ear_top * 100:.1f}', f'cap_verts={len(cap.data.vertices)}', f'cards={len(uv_cards) // 3}')
    return [obj for obj, _ in parts]


def skull_and_ears(info):
    """The skull's half width above the ears, and each ear's vertices (side +1/-1:
    the sign of x), picked as head vertices standing out past the skull."""
    head = [i for i in range(len(info.co)) if info.bone[i] == Body.HEAD]
    skull = max(abs(info.co[i].x) for i in head if info.co[i].z > info.eye_z + .085)
    ears = {sx: [info.co[i] for i in head if info.co[i].x * sx > skull + .004 and abs(info.co[i].z - info.eye_z) < .07] for sx in (-1, 1)}
    return skull, ears


def make_fringe(info, spec, slots):
    """What's left of the hair on a bald head (MakeHuman has none): a horseshoe of
    short wispy cards round the back and over the ears, from `low` below the eyes
    at the nape to `high` above them, thinning toward its top edge, and a few
    longer wild wisps sticking out. Slot Fringe (card material, the beard's
    strand texture, tinted)."""
    import random
    rnd = random.Random(spec.get('seed', 3))
    locks = spec.get('locks', False)   # the sailor's grey hair under his cap: the beard's locks (Bobert keeps his strands)
    _, chin, head_y = face_marks(info)
    skull, ears = skull_and_ears(info)
    ear_front = min(c.y for e in ears.values() for c in e) if all(ears.values()) else head_y
    low, high = spec.get('low', .045), spec.get('high', .06)
    from mathutils.kdtree import KDTree
    ear_pts = [c for e in ears.values() for c in e]
    ear_tree = KDTree(max(1, len(ear_pts)))
    for k, c in enumerate(ear_pts): ear_tree.insert(c, k)
    ear_tree.balance()
    # Points scattered over the scalp's faces (its vertices are too sparse), by area.
    M = info.obj.matrix_world
    body_bm = bmesh.new(); body_bm.from_mesh(info.obj.data); body_bm.verts.ensure_lookup_table(); body_bm.normal_update()
    faces = [f for f in body_bm.faces if all(info.bone[v.index] == Body.HEAD for v in f.verts)]
    count, wild = spec.get('cards', 260), spec.get('wild', 30)
    area = sum(f.calc_area() for f in faces)
    cands = []
    for f in faces:
        vs = [M @ v.co for v in f.verts]
        for _ in range(int(f.calc_area() / area * 9000)):
            a, b = rnd.random(), rnd.random()
            if a + b > 1: a, b = 1 - a, 1 - b
            k = rnd.randrange(1, len(vs) - 1)
            c = vs[0] + (vs[k] - vs[0]) * a + (vs[k + 1] - vs[0]) * b
            if ear_tree.find(c)[2] < .008: continue                                 # not on the ears
            if c.y < ear_front + .015 or not (info.eye_z - low < c.z < info.eye_z + high): continue
            if c.z < info.eye_z - .015 and c.y < ear_front + .05: continue          # below the ear only behind it (the nape), no sideburns
            n = (M.to_3x3() @ f.normal).normalized()
            if n.z < -.3: continue
            top = (c.z - (info.eye_z - low)) / (low + high)
            if rnd.random() > 1.1 - top * .8: continue                              # thinner toward the top edge
            cands.append((c, n, top))
    body_bm.free()
    rnd.shuffle(cands)
    scalp = BVHTree.FromObject(info.obj, bpy.context.evaluated_depsgraph_get()); Mi = M.inverted()
    bm, uv_cards = bmesh.new(), []
    for k, (co, n, top) in enumerate(cands[:count + wild]):
        long_ = k >= count
        length = rnd.uniform(.03, .055) if long_ else rnd.uniform(.018, .04)
        width = rnd.uniform(.006, .011) * (1.6 if locks else 1.)
        up = Vector((0, 0, 1))
        # Out from the scalp, back and a little up; the wild ones straggle up and out.
        along = Vector((0, 1, -.35)) - n * Vector((0, 1, -.35)).dot(n)                # back and down over the scalp
        out = (along.normalized() * (.5 if long_ else 1.) + n * (.8 if long_ else .18) + up * ((.5 if long_ else 0.) + rnd.uniform(-.2, .2)) + Vector((rnd.uniform(-.25, .25), 0, 0))).normalized()
        side = out.cross(n); side = side.normalized() if side.length > 1e-4 else Vector((1, 0, 0))
        curl = rnd.uniform(-1, 1)
        u0, u1 = lock_uv(rnd) if locks else (lambda u: (u, u + .15))(rnd.uniform(0, .85))
        col = []
        p, pn = co.copy(), n.copy()
        for s in range(5):
            t = s / 4
            if s:
                p = p + (out + side * curl * .5 * t) * (length / 4)
                if not long_:   # a short wisp lies over the scalp, lifting a little toward its tip
                    hit, normal, _, _ = scalp.find_nearest(Mi @ p)   # the tree is in the body's own (unscaled) space
                    if hit is not None:
                        pn = (M.to_3x3() @ normal).normalized(); p = M @ hit + pn * (.003 + .004 * t)
            col.append((bm.verts.new(p - side * width / 2), bm.verts.new(p + side * width / 2), 1 - t))
        for a, b in zip(col, col[1:]):
            f = bm.faces.new((a[0], a[1], b[1], b[0]))
            uv_cards.append((f, ((u0, a[2]), (u1, a[2]), (u1, b[2]), (u0, b[2]))))
    uvl = bm.loops.layers.uv.new('UVMap')
    for f, uvs in uv_cards:
        for loop, uv in zip(f.loops, uvs): loop[uvl].uv = uv
    obj = new_object('fringe', bm)
    obj.data.materials.append(slot_material('Fringe'))
    skin_from_body(obj, info)
    slots['Fringe'] = ({'type': 'hair', 'texture': 'Textures/beard_locks.png', 'tint': spec['tint']} if locks
                       else {'type': 'card', 'texture': 'Textures/beard_strands.png', 'tint': spec['tint']})
    print('CHUCK_FRINGE', f'cards={len(uv_cards) // 4}', f'candidates={len(cands)}')
    return [obj]


def _image_array(src):
    import numpy as np
    img = bpy.data.images.load(str(src), check_existing=False)
    w, h = img.size
    px = np.empty(w * h * 4, np.float32); img.pixels.foreach_get(px)
    bpy.data.images.remove(img)
    return px.reshape(h, w, 4), w, h   # rows bottom-up (Blender), linear 0-1 as stored


def _save_array(arr, name, w, h):
    img = bpy.data.images.new(name, w, h, alpha=True)
    img.pixels.foreach_set(arr.astype('float32').ravel())
    path = TEX / f'{name}.png'
    TEX.mkdir(parents=True, exist_ok=True)
    img.filepath_raw = str(path); img.file_format = 'PNG'; img.save()
    bpy.data.images.remove(img)
    return path


def fine_lash_texture(src):
    """Textures/<lashes>_fine.png (user 2026-10-29: "everyone looks like they have thick mascara on"). The
    MakeHuman lashes are a cosmetic set: dense, long, jet black, with a full lower row. Here the strands are
    thinned to their cores (alpha through a high smoothstep) and the lower rows (the bottom half of the
    sheet) all but gone, the few that stay short and faint; white, so the slot's tint is the lash colour."""
    import numpy as np
    path = TEX / f'{src.stem}_fine.png'
    if path.exists(): return path
    px, w, h = _image_array(src)
    a = px[..., 3]
    t = np.clip((a - .5) / .45, 0, 1); a2 = t * t * (3 - 2 * t)
    y = 1 - np.arange(h)[:, None] / (h - 1) + np.zeros((1, w))   # 0 at the top of the sheet (Blender rows run up)
    x = np.arange(w)[None, :] / (w - 1) + np.zeros((h, 1))
    # The lower lids' rows: the sheet's lower right (the upper lids' two rows end left of x .74, above y .6).
    lower = (y > .57) | ((x > .74) & (y > .5))
    a2 = np.where(lower, a2 * .45, a2 * .9)   # the card master clips at a third: a lower lash keeps only its thickest cores
    out = np.dstack([np.full_like(a, .85)] * 3 + [a2])
    path = _save_array(out, f'{src.stem}_fine', w, h)
    print('CHUCK_LASH_TEXTURE', path.name, f'cover_before={(a > .33).mean():.3f}', f'after={(a2 > .33).mean():.3f}')
    return path


def soft_eye_texture(src):
    """Textures/<eyes>_eye_soft.png (2026-10-29): MakeHuman's eyeballs have flat, bright whites, which with
    no shadow from the lids read as a doll's. The whites are taken down and warmed a little, darkening
    toward the eyeball's edge (the lids' shade); the iris and the cornea's clear corner as they were."""
    import numpy as np
    path = TEX / f'{src.stem}_soft.png'
    if path.exists(): return path
    px, w, h = _image_array(src)
    v, u = np.mgrid[0:h, 0:w]
    u = (u + .5) / w; v = (v + .5) / h
    sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
    # The two eyeballs (the layout of every MakeHuman eye texture, v up): their irises' centres.
    d = np.minimum(np.hypot(u - .707, v - .703), np.hypot(u - .293, v - .297))
    white = sm(.122, .14, d)                                       # outside the iris and its dark ring
    shade = .9 * (1 - .2 * sm(.16, .3, d))                         # whites down a little, more toward the edge
    warm = np.array([1., .965, .93])
    k = 1 - white[..., None] * (1 - shade[..., None] * warm)
    out = px.copy(); out[..., :3] = px[..., :3] * k
    path = _save_array(out, f'{src.stem}_soft', w, h)
    print('CHUCK_EYE_TEXTURE', path.name)
    return path


def stubble_texture():
    """Textures/scalp_stubble.png: short hairs on a clear ground, tiling, all
    running along V (on the scalp shell: out from the crown). White, so the
    slot's tint is the hair's colour; alpha is the hair. Deterministic."""
    path = TEX / 'scalp_stubble.png'
    if path.exists(): return 'Textures/scalp_stubble.png'
    import numpy as np
    N, rng = 512, np.random.default_rng(7)
    rgb, a = np.full((N, N), .85), np.zeros((N, N))
    for _ in range(11000):
        x0, y0 = rng.uniform(0, N, 2)
        ang, L, w = math.pi / 2 + rng.normal(0, .3), rng.uniform(9, 20), rng.uniform(1., 1.8)
        dx, dy = math.cos(ang), math.sin(ang)
        xs = np.arange(int(min(x0, x0 + dx * L)) - 3, int(max(x0, x0 + dx * L)) + 4)
        ys = np.arange(int(min(y0, y0 + dy * L)) - 3, int(max(y0, y0 + dy * L)) + 4)
        X, Y = np.meshgrid(xs, ys)
        px, py = X - x0, Y - y0
        t = np.clip((px * dx + py * dy) / L, 0, 1)
        cov = np.clip(w / 2 + .5 - np.hypot(px - t * dx * L, py - t * dy * L), 0, 1) * (1 - .45 * t)   # thinning to the tip
        Yi, Xi = Y % N, X % N
        shade = rng.uniform(.7, 1.)
        rgb[Yi, Xi] = rgb[Yi, Xi] * (1 - cov) + shade * cov
        a[Yi, Xi] = np.maximum(a[Yi, Xi], cov)
    img = bpy.data.images.new('scalp_stubble', N, N, alpha=True)
    img.pixels.foreach_set(np.dstack([rgb, rgb, rgb, a]).astype(np.float32).ravel())
    TEX.mkdir(parents=True, exist_ok=True)
    img.filepath_raw = str(path); img.file_format = 'PNG'; img.save()
    print('CHUCK_STUBBLE_TEXTURE', f'coverage={a.mean():.2f}')
    return 'Textures/scalp_stubble.png'


def make_scalp(info, spec, slots, hair, natural=None, faces=None, name='scalp', slot='Scalp'):
    """Hair on the scalp itself (user 2026-10-11: hair that ends in a hard hem on
    bare skin reads as a wig; the gnome's receding hair needs grey stubble where
    it has receded). A shell just off the scalp, carrying the body's weights,
    with short hairs (stubble_texture) whose density is the vertex colour: full
    under the hair objects `hair`, fading to nothing `fade` past their edge, and
    where the hair has receded (`natural`: + above the hairline it once had)
    `recede.density` of it. Slot Scalp (type stubble), tinted.
    With `faces` (a test on the body's bmesh faces), `name` and `slot`, the same shell
    elsewhere: the beard's shade under strand beards (make_beard_shade)."""
    from mathutils.kdtree import KDTree
    clamp = lambda x: min(1., max(0., x))
    step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(clamp((x - a) / (b - a)))
    M = info.obj.matrix_world; Mi, R = M.inverted(), M.to_3x3()
    dg = bpy.context.evaluated_depsgraph_get()
    g = info.obj.vertex_groups['ears'].index
    ears = [info.co[v.index] for v in info.obj.data.vertices if any(x.group == g and x.weight > .5 for x in v.groups)]
    ear_kd = KDTree(len(ears))
    for k, c in enumerate(ears): ear_kd.insert(c, k)
    ear_kd.balance()
    ear_back = max(c.y for c in ears)
    # The scalp's faces (head and neck, the forehead up and the nape), subdivided: the body's are too coarse for a 1 cm fade.
    bm = bmesh.new(); bm.from_mesh(info.obj.data); bm.verts.ensure_lookup_table()
    def scalp_face(f):
        if not all(info.bone[v.index] in (Body.HEAD, Body.NECK) for v in f.verts): return False
        return any(info.co[v.index].z > info.brow_z - .01 or (info.co[v.index].y > ear_back - .03 and info.co[v.index].z > info.neck.z) for v in f.verts)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if not (faces or scalp_face)(f)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.transform(M)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=2, use_grid_fill=True)
    body = BVHTree.FromObject(info.obj, dg)
    trees = [] if callable(hair) else [(BVHTree.FromObject(o, dg), o.matrix_world.inverted()) for o in hair]
    bm.verts.ensure_lookup_table()
    pos, nrm, covered = [], [], []
    for v in bm.verts:
        hit, n, _, _ = body.find_nearest(Mi @ v.co)
        p, n = M @ hit, (R @ n).normalized()
        pos.append(p); nrm.append(n)
        hit_any = callable(hair) and hair(p)
        for tree, Ti in trees:   # any of the hair straight out from here (or just under the skin)
            o, d = Ti @ (p - n * .003), Ti.to_3x3() @ n
            if tree.ray_cast(o, d.normalized(), .053 * d.length)[0] is not None: hit_any = True; break
        covered.append(hit_any)
    def tree_of(flag):
        idx = [i for i, c in enumerate(covered) if c == flag]
        kd = KDTree(max(1, len(idx)))
        for k, i in enumerate(idx): kd.insert(pos[i], k)
        kd.balance()
        return kd, bool(idx)
    (in_kd, any_in), (out_kd, any_out) = tree_of(True), tree_of(False)
    fade, inner, deep = spec.get('fade', .012), spec.get('inner', .004), spec.get('deep', .025)
    recede = spec.get('recede')
    dens = []
    for i, p in enumerate(pos):
        if covered[i]: sd = out_kd.find(p)[2] if any_out else 1.
        else: sd = -in_kd.find(p)[2] if any_in else -1.
        d = step(-fade, inner, sd) ** .6   # thick soon after the edge, thinning out over the last of the fade
        if recede and natural:   # never down to the brows, where the old hairline sweeps to the temples
            d = max(d, recede['density'] * step(-.006, .008, natural(p)) * step(info.brow_z + .006, info.brow_z + .018, p.z))
        d *= step(.004, .012, ear_kd.find(p)[2])   # never on the ears
        # -1: deep under the hair, unseen under a cap of cards; strands show it, so then it stays, solid.
        dens.append(d if sd < deep or callable(hair) else -1.)
    # Solid colour well inside the hair (green; 2026-10-29): the shell itself painted the hair's colour, not
    # stubble on skin, so no skin shows between strands, near or far.
    solid = [step(*spec.get('solid', (.01, .022)),(out_kd.find(p)[2] if any_out else 1.)) if covered[i] and spec.get('solid', True) else 0.
             for i, p in enumerate(pos)]
    off = spec.get('offset', .0007)
    col = bm.verts.layers.float_color.new('Col')   # set before any deletion renumbers the vertices
    gone = set()
    for v, p, n, d, sl in zip(bm.verts, pos, nrm, dens, solid):
        if spec.get('stubble') is False: d = sl   # solid only (the beard's shade): no speckled stubble round its edge
        v.co = p + n * off
        v[col] = (max(0., d), sl, 0., 1.) if d >= 0 else (1., sl, 0., 1.)
        if d <= .002: gone.add(v)
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(v in gone for v in f.verts)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    # UVs: round an axis from the crown (up and back) to the chin, the hairs
    # running out from the crown; the seam behind, at the nape, under the hair.
    _, _, head_y = face_marks(info)
    centre = Vector((0, head_y, info.eye_z + .01))
    axis = Vector((0, .6, .8)).normalized()
    ref = (Vector((0, -1, 0)) - axis * Vector((0, -1, 0)).dot(axis)).normalized()
    ref2 = axis.cross(ref)
    tile = spec.get('tile', .04)
    span = 2 * math.pi * .09 / tile
    uvl = bm.loops.layers.uv.new('UVMap')
    for f in bm.faces:
        uvs = []
        for loop in f.loops:
            d = (loop.vert.co - centre).normalized()
            uvs.append([math.atan2(d.dot(ref2), d.dot(ref)) * .09 / tile, math.acos(max(-1., min(1., d.dot(axis)))) * .09 / tile])
        if max(u for u, _ in uvs) - min(u for u, _ in uvs) > span / 2:
            for uv in uvs:
                if uv[0] < 0: uv[0] += span
        for loop, uv in zip(f.loops, uvs): loop[uvl].uv = uv
    count = len(bm.faces)
    obj = new_object(name, bm)
    obj.data.materials.append(slot_material(slot))
    for poly in obj.data.polygons: poly.use_smooth = True
    skin_from_body(obj, info)
    slots[slot] = {'type': 'stubble', 'texture': stubble_texture(), 'tint': spec['tint']}
    print('CHUCK_SCALP', slot, f'faces={count}', f'covered={sum(covered)}/{len(covered)}', f'receded={bool(recede and natural)}')
    return [obj]


def make_beard_shade(info, grooms, colour, slots):
    """The skin under a strand beard painted the beard's colour (2026-10-29, user: the fighter's beard
    "appears white/gray" in the cutscenes): a few metres off, strands are thinner than a pixel and Unreal
    draws them part see-through, so pale skin under a dark beard turned it grey. make_scalp's shell over
    the beard's roots (several within 12 mm), never on the lips; it carries the jaw's weights, so it opens
    with the mouth. Slot BeardShade."""
    from mathutils.kdtree import KDTree
    roots = [P[0] for g, grp in grooms.items() if g.startswith('Beard') for P, _ in grp['strands']]
    if len(roots) < 50: return []
    kd = KDTree(len(roots))
    for k, r in enumerate(roots): kd.insert(r, k)
    kd.balance()
    mouth = Mouth(info)
    def faces(f):
        return all(info.bone[v.index] in (Body.HEAD, Body.NECK) for v in f.verts) and \
            any(kd.find(info.co[v.index])[2] < .015 for v in f.verts)
    def covered(p):
        if mouth.in_front(p) and mouth.gap(p, .01) < 1.: return False   # well clear of the lips
        return len(kd.find_range(p, .01)) >= 10   # only well inside the beard: never an outline round it
    spec = {'tint': [c * .9 for c in colour], 'fade': .001, 'inner': .001, 'solid': (.012, .024), 'stubble': False}
    return make_scalp(info, spec, slots, covered, faces=faces, name='beard_shade', slot='BeardShade')


def make_earring(info, spec, slots):
    """A plain metal ring through one ear lobe (`side`: 'right' or 'left'), hanging
    in the plane of the ear. Slot Earring."""
    _, ears = skull_and_ears(info)
    left = 1. if info.shoulder.x > 0 else -1.
    sx = -left if spec.get('side', 'right') == 'right' else left
    lobe = min(ears[int(sx)], key=lambda c: c.z)
    R, r = spec.get('radius', .016), spec.get('wire', .0022)
    centre = lobe + Vector((sx * .002, 0., -R * .8))
    if spec.get('plug'):   # (2026-12-07, Zephyros) a thick gold ring set in the stretched lobe, not hanging below it
        centre = lobe + Vector((sx * .001, 0., R + r * .6))
    bm = bmesh.new()
    ring, sides = 24, 8
    loops = []
    for k in range(ring):
        a = 2 * math.pi * k / ring
        d = Vector((0., math.cos(a), math.sin(a)))                      # in the ear's plane (y-z)
        d = Matrix.Rotation(math.radians(sx * 25), 3, 'Z') @ d          # turned a little forward with the ear
        p = centre + d * R
        t = d.cross(Matrix.Rotation(math.radians(sx * 25), 3, 'Z') @ Vector((1., 0., 0.))).normalized()
        loops.append([bm.verts.new(p + (d * math.cos(2 * math.pi * j / sides) + d.cross(t) * math.sin(2 * math.pi * j / sides)) * r) for j in range(sides)])
    for k in range(ring):
        a_, b_ = loops[k], loops[(k + 1) % ring]
        for j in range(sides): bm.faces.new((a_[j], a_[(j + 1) % sides], b_[(j + 1) % sides], b_[j]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    obj = new_object('earring', bm)
    obj.data.materials.append(slot_material('Earring'))
    for p in obj.data.polygons: p.use_smooth = True
    for g in list(obj.vertex_groups): obj.vertex_groups.remove(g)
    skin_to(obj, info.rig, [{'head': 1.}] * len(obj.data.vertices))
    box_uv(obj, 60.)
    slots['Earring'] = {'type': 'fabric', 'fabric': spec.get('fabric', 'metal_plate_02'), 'tint': spec['tint'],
                        'tile_cm': TILE_CM[spec.get('fabric', 'metal_plate_02')], 'gain': fabric_gain(spec.get('fabric', 'metal_plate_02'))}
    return [obj]


def slot_material(name):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    return m


def build(name, spec, extra=None):
    """extra(info, slots, hide) -> [meshes]: more pieces after the outfit and hair, skinned to
    info.rig (Tools/build_temple_heroes.py's armour, robes and gear); it may set hide[i] for skin
    it covers. Output goes to OUT/<name> (the heroes point OUT at their own folder)."""
    reset_scene()
    BRAID_PATHS.clear(); HANDLEBAR_PATHS.clear()
    body = HumanService.create_human(scale=.1, macro_detail_dict=spec['macro'])
    # Proportion targets on top of the macro sliders (the dwarf: short legs, broad torso, big hands and head),
    # before the rig, so the rig is fitted to the shape.
    for target, weight in spec.get('targets', {}).items():
        path = TargetService.target_full_path(target)
        if not path: raise ValueError(f'No MakeHuman target {target}')
        TargetService.load_target(body, path, weight=weight, name=target)
    HumanService.add_builtin_rig(body, 'game_engine')
    rig = body.parent
    parts = {}
    def asset(kind, path):
        obj = HumanService.add_mhclo_asset(str(path), body, asset_type=kind, subdiv_levels=0)
        parts[kind] = obj
    asset('Eyes', DATA / 'eyes/high-poly/high-poly.mhclo')
    if spec.get('face'):   # a speaking mouth opens: teeth and a tongue behind the lips (MakeHuman CC0), not a void
        asset('Teeth', DATA / 'teeth/teeth_base/teeth_base.mhclo')
        asset('Tongue', DATA / 'tongue/tongue01/tongue01.mhclo')
    asset('Eyebrows', DATA / f"eyebrows/{spec['eyebrows']}/{spec['eyebrows']}.mhclo")
    asset('Eyelashes', DATA / f"eyelashes/{spec['eyelashes']}/{spec['eyelashes']}.mhclo")
    if spec.get('hair'): asset('Hair', DATA / f"hair/{spec['hair']}/{spec['hair']}.mhclo")
    # Bake the shape; keep the skirt helper if the outfit needs it, then drop the helpers.
    STRANDS.store_rest(body)   # the base mesh's own shape: the hair pack's guides are carried from it
    moved = expression_offsets(body) if spec.get('face') else None
    TargetService.bake_targets(body)
    skirt_src = skirt_source(body) if any(it['piece'] in SKIRTED for it in spec['outfit']) else None
    joints = joint_positions(body) if spec.get('face') else {}   # MPFB's face joint markers live on helpers, about to go
    apply_modifier(body, 'MASK')
    for obj in parts.values():
        if obj and obj.data.shape_keys:
            activate(obj); bpy.ops.object.shape_key_remove(all=True, apply_mix=True)
        for m in list(obj.modifiers):
            if m.type not in ('ARMATURE',): activate(obj); bpy.ops.object.modifier_apply(modifier=m.name)
    # Clothing from the outfit.
    eye_z = sum((parts['Eyes'].matrix_world @ v.co).z for v in parts['Eyes'].data.vertices) / len(parts['Eyes'].data.vertices)
    info = Body(body, rig, eye_z)
    # The mouth (the parting of the lips, at the front of the face): where a pipe's bit sits.
    nose, chin, _ = face_marks(info)
    lip_z = nose.z - .3 * (nose.z - chin.z)
    lip_y = min((c.y for i, c in enumerate(info.co) if info.bone[i] == Body.HEAD and abs(c.x) < .008 and abs(c.z - lip_z) < .006), default=nose.y + .01)
    mouth = Vector((0., lip_y, lip_z))
    if spec.get('face'): add_face_rig(info, parts, joints, moved)
    hide = [False] * len(info.co)
    skirt = None
    if skirt_src:
        skirt = Body(skirt_src, rig, eye_z); skirt.floor, skirt.top = info.floor, info.top
        # Legs under a long skirt can't be seen: the skin goes, as under other cloth.
        if any(it['piece'] in ('skirt', 'apron') for it in spec['outfit']):
            hem = max([it.get('hem', .07) for it in spec['outfit'] if it['piece'] == 'skirt'] or [.07])
            hide = [info.bone[i] in Body.LEGS | {'pelvis'} and info.floor + (.09 if hem < .3 else .02) + hem < c.z < info.waist_z - .1 for i, c in enumerate(info.co)]
            if spec.get('bare_legs'): hide = [h and info.co[i].z > info.knee.z + .1 for i, h in enumerate(hide)]   # (bare shins under the hem: kept to over the knee)
    meshes = [body] + [o for o in parts.values() if o]
    slots = {}
    hats = []
    for item in spec['outfit']:
        piece = item['piece']; slot = item.get('slot', piece.capitalize())
        if piece == 'tricorn':   # a built hat, not cut from the body; not counted in the height (as a hero's hat)
            trim = item.get('trim')
            if trim:
                slots['TricornTrim'] = {'type': 'fabric', 'fabric': trim['fabric'], 'tint': trim['tint'], 'tile_cm': TILE_CM[trim['fabric']], 'gain': fabric_gain(trim['fabric'], CLOTH)}
            hats += make_tricorn(info, item, slot_material(slot), slot_material('TricornTrim') if trim else None)
            slots[slot] = {'type': 'fabric', 'fabric': item['fabric'], 'tint': item['tint'], 'tile_cm': TILE_CM[item['fabric']], 'gain': fabric_gain(item['fabric'], CLOTH)}
            continue
        if piece == 'uniformcap':   # (2026-12-13) a built cap, as the tricorn; its peak and badge are their own slots
            def cloth(name, it): slots[name] = {'type': 'fabric', 'fabric': it['fabric'], 'tint': it['tint'], 'tile_cm': TILE_CM[it['fabric']], 'gain': fabric_gain(it['fabric'], CLOTH)}
            cloth(slot, item); cloth('CapVisor', item['peak'])
            if item.get('badge'): cloth('CapBadge', item['badge'])
            hats += make_uniform_cap(info, item, slot_material(slot), slot_material('CapVisor'), slot_material('CapBadge') if item.get('badge') else None)
            continue
        if piece == 'trim':
            item = dict(item, of_opts=next(it for it in spec['outfit'] if it.get('id', it['piece']) == item['of']))
        if piece == 'bootstrap':
            item = dict(item, boots_opts=next(it for it in spec['outfit'] if it['piece'] == 'boots'))
        skirted = piece in SKIRTED or (piece == 'trim' and item['of_opts']['piece'] in SKIRTED)   # a coat skirt's trim is cut from the same helper
        if item.get('stars'): item = dict(item, _star_material=slot_material(item['stars'].get('slot', 'Trim')))
        obj, keep = make_piece(skirt if skirted else info, piece, item, slot_material(slot))
        if skirted: seat_skirt(obj, info) if spec.get('seated') else stride_skirt(obj, info, item) if item.get('stride') else soften_skirt(obj, info, item)
        meshes.append(obj)
        folder = ROOT / item['folder'] if 'folder' in item else CLOTH
        slots[slot] = {'type': 'fabric', 'fabric': item['fabric'], 'tint': item['tint'], 'tile_cm': TILE_CM[item['fabric']], 'gain': fabric_gain(item['fabric'], folder)}
        if 'folder' in item: slots[slot]['folder'] = item['folder']
        if piece == 'helmet' and item.get('nasal'): meshes.append(nasal_guard(info, slot_material(slot)))
        rigid = item.get('rigid') or item.get('of_opts', {}).get('rigid')
        if rigid: rigidify(obj, info, rigid)
        if PIECES[piece]['hides']: hide = [h or k for h, k in zip(hide, keep)]
    if skirt_src: bpy.data.objects.remove(skirt_src)
    if spec.get('hide_hands'):   # the gnome's hands are always inside his sleeves: no hands at all
        HANDS = ('hand_', 'thumb_', 'index_', 'middle_', 'ring_', 'pinky_')
        hide = [h or (info.bone[i] or '').startswith(HANDS) for i, h in enumerate(hide)]
    if spec.get('beard'):
        meshes += make_beard(info, dict(spec['beard'], _outfit=spec['outfit']), slots)
    hair = [parts['Hair']] if parts.get('Hair') else []   # what covers the scalp: MakeHuman's hair, or make_hair's cap
    if spec.get('braided_hair'):
        made = make_hair(info, spec['braided_hair'], slots)
        meshes += made; hair.append(made[0])
    if spec.get('ponytail'):
        meshes += make_ponytail(info, spec['ponytail'], slots)
    if spec.get('fringe'): meshes += make_fringe(info, spec['fringe'], slots)     # Bobert's wisps round a bald head
    if spec.get('earring'):   # (2026-12-06: a list for one in each ear, Zephyros)
        for e in (spec['earring'] if isinstance(spec['earring'], list) else [spec['earring']]): meshes += make_earring(info, e, slots)
    if spec.get('hardware'):   # the captain's brass: buckles and buttons
        hw = spec['hardware']
        slots['Brass'] = {'type': 'fabric', 'fabric': hw.get('fabric', 'metal_plate_02'), 'tint': hw['tint'],
                          'tile_cm': TILE_CM[hw.get('fabric', 'metal_plate_02')], 'gain': fabric_gain(hw.get('fabric', 'metal_plate_02'))}
        meshes += make_hardware(info, dict(hw, _outfit=spec['outfit']), slot_material('Brass'))
    sized = list(meshes)   # what sets the height: the body and the kit's outfit (not a hero's helmet, hat or props)
    meshes += hats
    if extra: meshes += extra(info, slots, hide)
    grooms = {}
    if spec.get('groom'):   # strand hair (Tools/npc_strands.py), after the hats it lies under
        beard_obj = next((o for o in meshes if o.name.split('.')[0] == 'beard'), None)
        kit = _types.SimpleNamespace(Body=Body, face_marks=face_marks, Mouth=Mouth, front_hairline=front_hairline, handlebars=HANDLEBAR_PATHS)
        grooms = STRANDS.make_grooms(kit, info, spec['groom'], meshes, beard_obj, BRAID_PATHS)
        # The strands replace the beard's mass and cards (its volume only shaped them); the rings stay.
        for o in [o for o in meshes if o.name.split('.')[0] in ('beard', 'beard_strands')]:
            meshes.remove(o); sized.remove(o) if o in sized else None; bpy.data.objects.remove(o)
        for slot in ('Beard', 'BeardStrands'): slots.pop(slot, None)
        for o in [o for o in meshes if o.name.split('.')[0] == 'braid' and any(e.get('style') == 'braid' for e in spec['groom'])]:
            meshes.remove(o); sized.remove(o) if o in sized else None; bpy.data.objects.remove(o)
        if any(e.get('comb', {}).get('to') == 'braid' for e in spec['groom']):   # strands combed into the braid replace make_hair's cap and its cards
            for o in [o for o in meshes if o.name.split('.')[0] in ('hair', 'hair_strands')]:
                if o in hair: hair.remove(o)
                meshes.remove(o); sized.remove(o) if o in sized else None; bpy.data.objects.remove(o)
            for slot in ('Hair', 'HairStrands'): slots.pop(slot, None)
        if grooms and not hair:   # the scalp's stubble fades out past the strands' roots
            kd, n = STRANDS.roots_tree(grooms, [g for g in grooms if g.startswith('Hair')])
            # Inside the hair: several roots near (the pack's roots come in clumps; one root within 7 mm left holes).
            if n > 1: hair = lambda p, kd=kd: len(kd.find_range(p, .012)) >= 4
    scalp = spec.get('scalp')
    head_hair = next((e for e in spec.get('groom') or [] if e['group'] == 'Hair'), None)
    if scalp is None and head_hair and callable(hair):
        # Every strand-haired head gets a scalp under its hair (2026-10-29: bare skin glowed red between the
        # strands, and from afar, where strands thin to nothing, the head read as its skin): the hair's own colour.
        scalp = {'tint': [c * .8 for c in head_hair.get('colour', [.1, .07, .05])], 'fade': .015}
    if scalp:
        spec = dict(spec, scalp=scalp)
        natural = None
        if spec['scalp'].get('recede'):   # the hairline he once had, below the receded one
            root = info.eye_z + spec.get('braided_hair', {}).get('ear_root', .005)
            natural = lambda p: p.z - front_hairline(info, p, spec['scalp']['recede']['hairline'], root)
        meshes += make_scalp(info, spec['scalp'], slots, hair, natural)
    beard_entry = next((e for e in spec.get('groom') or [] if e['group'] == 'Beard'), None)
    if grooms and beard_entry:   # the skin under a strand beard in its colour (seen through it from afar)
        meshes += make_beard_shade(info, grooms, beard_entry.get('colour', [.1, .07, .05]), slots)
    # Skin fully under cloth goes (a face survives if any corner shows).
    bm = bmesh.new(); bm.from_mesh(body.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if all(hide[v.index] for v in f.verts)], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(body.data); bm.free()
    # Materials and the textures they use.
    TEX.mkdir(parents=True, exist_ok=True)
    def keep_texture(src):
        src = Path(src); dst = TEX / src.name
        if not dst.exists() or dst.stat().st_size != src.stat().st_size: shutil.copy2(src, dst)
        return f'Textures/{src.name}'
    skin_dir = DATA / 'skins' / spec['skin']
    skin_png = next(p for p in skin_dir.glob('*.png') if 'diffuse' in p.name or p.name.endswith('.png'))
    if spec.get('skin_texture'): skin_png = ROOT / spec['skin_texture']   # the zombie's decayed skin (Tools/build_zombie_textures.py)
    def assign(obj, slot):
        obj.data.materials.clear(); obj.data.materials.append(slot_material(slot))
        for poly in obj.data.polygons: poly.material_index = 0
    assign(body, 'Skin'); slots['Skin'] = {'type': 'skin', 'texture': keep_texture(skin_png)}
    if spec.get('skin_tint'): slots['Skin']['tint'] = spec['skin_tint']   # the zombie's dead grey
    if spec.get('skin_subsurface'): slots['Skin']['subsurface'] = spec['skin_subsurface']   # the zombie's dead flesh: no warm glow through it
    # The zombie keeps the old eyes and lashes (user 2026-10-29: "aside from zombies they're fine as is").
    natural = not spec.get('skin_texture') or spec.get('natural', False)   # (Zephyros' grey skin keeps the soft eyes and fine lashes)
    if spec.get('eye_texture'): eye_png = ROOT / spec['eye_texture']   # Bobert's closed eyes, the zombie's clouded ones
    elif natural: eye_png = soft_eye_texture(DATA / f"eyes/materials/{spec['eyes']}_eye.png")
    else: eye_png = DATA / f"eyes/materials/{spec['eyes']}_eye.png"
    assign(parts['Eyes'], 'Eye'); slots['Eye'] = {'type': 'eye', 'texture': keep_texture(eye_png)}
    for kind, tex, tint in (('Teeth', DATA / 'teeth/teeth_base/teeth.png', spec.get('teeth_tint', [.62, .56, .47])),
                            ('Tongue', DATA / 'tongue/tongue01/tongue01_diffuse.png', [.55, .4, .38])):
        if kind in parts:   # in the mouth's shade: dimmed a little, glossy
            assign(parts[kind], kind); slots[kind] = {'type': 'teeth', 'texture': keep_texture(tex), 'tint': tint}
    brow_png = ROOT / spec['brow_texture'] if spec.get('brow_texture') else next((DATA / f"eyebrows/{spec['eyebrows']}").glob('*.png'))   # the old elf's grey (Tools/build_elf_textures.py)
    # Brows dithered like the beard locks (2026-10-28): hard-clipped they read as painted lines. Lashes stay
    # clipped: dithered, the lash texture's faint fringe showed as an orange smear on the lids.
    assign(parts['Eyebrows'], 'Brow'); slots['Brow'] = {'type': 'hair', 'texture': keep_texture(brow_png)}
    if spec.get('brow_tint'): slots['Brow']['tint'] = spec['brow_tint']   # the dwarf's auburn brows to match his beard
    lash_dir = DATA / f"eyelashes/{spec['eyelashes']}"
    lash_png = next(lash_dir.glob('*.png'))
    assign(parts['Eyelashes'], 'Lash'); slots['Lash'] = {'type': 'card', 'texture': keep_texture(fine_lash_texture(lash_png) if natural else lash_png)}
    if natural:   # coloured like the hair, a good deal darker (lashes are darker than the hair on top), never jet black
        hair_col = next((e['colour'] for e in spec.get('groom') or [] if e.get('colour')), None) or spec.get('lash_colour')
        slots['Lash']['tint'] = [max(.03, c * .45) for c in hair_col] if hair_col else [.05, .036, .027]
        if spec.get('lash_tint'): slots['Lash']['tint'] = spec['lash_tint']
    if 'Hair' in parts:
        hair_dir = DATA / f"hair/{spec['hair']}"
        # Dithered like the beard locks: a hard-clipped hairline reads as a wig's edge.
        assign(parts['Hair'], 'Hair'); slots['Hair'] = {'type': 'hair','texture': keep_texture(next(hair_dir.glob('*diffuse*.png')))}
    # Face +X and stand exactly spec height tall (cap included), feet on the ground.
    lo = min((o.matrix_world @ v.co).z for o in sized for v in o.data.vertices)
    hi = max((o.matrix_world @ v.co).z for o in sized for v in o.data.vertices)
    scale = spec['height_cm'] / 100. / (hi - lo)
    M = Matrix.Translation((0, 0, 0)) @ Matrix.Rotation(math.radians(90), 4, 'Z') @ Matrix.Scale(scale, 4) @ Matrix.Translation((0, 0, -lo))
    for o in meshes:
        activate(o); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    for o in [rig] + meshes:
        o.matrix_world = M @ o.matrix_world
    bpy.ops.object.select_all(action='DESELECT')
    for o in [rig] + meshes: o.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    for o in meshes:
        o.parent = rig
        for m in o.modifiers:
            if m.type == 'ARMATURE': m.object = rig
    # One name for every human's rig: Unreal keeps the armature as the root
    # bone, and the shared skeleton (and the clips) need the same root.
    rig.name = 'HumanRig'
    # Export.
    out = OUT / name; out.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in [rig] + meshes: o.select_set(True)
    bpy.context.view_layer.objects.active = rig
    fbx = out / f'SK_{name}.fbx'
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'ARMATURE', 'MESH'}, **FBX)
    groom_out = {}
    for group, grp in grooms.items():
        abc = out / f'GR_{name}_{group}.abc'
        roots = STRANDS.export_groom(abc, grp['strands'], M, scale)
        mat = next(e for e in spec['groom'] if e.get('material', e['group']) == grp['material'])
        groom_out[group] = {'abc': f'{name}/{abc.name}', 'bone': grp['bone'], 'strands': len(grp['strands']),
                            'colour': mat.get('colour', [.1, .07, .05]), 'root': mat.get('root', .6), 'grey': mat.get('grey', 0.),
                            'grey_colour': mat.get('grey_colour', [.5, .5, .48]), 'roughness': mat.get('roughness', .5),
                            'specular': mat.get('specular', .5), 'roots_cm': roots}
        print('CHUCK_GROOM_EXPORTED', name, group, grp['bone'], len(grp['strands']))
    tris = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in meshes)
    lo2 = min((o.matrix_world @ v.co).z for o in meshes for v in o.data.vertices)
    hi2 = max((o.matrix_world @ v.co).z for o in meshes for v in o.data.vertices)
    print('CHUCK_HUMAN', name, f'tris={tris}', f'height_cm={(hi2 - lo2) * 100:.1f}', f'bones={len(rig.data.bones)}', sorted(slots))
    if REVIEW:
        render_review(name, meshes, slots, spec['height_cm'] / 180.)
    # In Unreal's component space (cm; FBX mirrors Y): the runtime places mouth props from it.
    m = M @ mouth
    mouth_cm = [round(m.x * 100, 1), round(-m.y * 100, 1), round(m.z * 100, 1)]
    print('CHUCK_HUMAN_MOUTH', name, mouth_cm)
    result = {'fbx': f'{name}/SK_{name}.fbx', 'height_cm': spec['height_cm'], 'tris': tris, 'slots': slots, 'mouth_cm': mouth_cm}
    if groom_out: result['grooms'] = groom_out
    return result


def render_review(name, meshes, slots, k=1.):
    import os
    preview = {'Mail': (.1, .11, .14), 'Skin': (.6, .42, .34), 'Eye': (.1, .08, .06), 'Brow': (.12, .08, .05), 'Lash': (.05, .04, .03), 'Hair': (.15, .1, .06)}
    k3 = lambda v: tuple(x * k for x in v)   # cameras scaled to the body (the dwarf is short)
    for slot, info in slots.items():
        m = bpy.data.materials.get(slot)
        if not m: continue
        c = preview.get(slot) or tuple(min(1., t * .55) for t in info.get('tint', (1, 1, 1)))
        if '_grey' in info.get('texture', '') or (slot.startswith('Hair') and 'tint' in info): c = (.5, .5, .48)   # the old elf's hair and brows
        m.diffuse_color = (*c, 1.)
    bpy.ops.mesh.primitive_plane_add(size=6)
    s = bpy.context.scene
    for tag, loc, rot in (('front', (2.6, -1.1, 1.15), (82, 0, 67)), ('back', (-2.6, 1.1, 1.15), (82, 0, 247)),
                          ('feet', (.9, -.5, .45), (60, 0, 60)), ('head', (.75, -.35, 1.68), (88, 0, 65)),
                          ('profile', (.03, -.62, 1.66), (88, 0, 0))):
        cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam')); s.collection.objects.link(cam)
        cam.location = k3(loc); cam.rotation_euler = tuple(math.radians(a) for a in rot); cam.data.lens = 45; s.camera = cam
        s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.color_type = 'MATERIAL'; s.display.shading.light = 'STUDIO'
        s.render.resolution_x, s.render.resolution_y = 800, 1000
        s.render.filepath = os.path.join(REVIEW, f'{name}_{tag}.png'); bpy.ops.render.render(write_still=True)


if __name__ == '__main__':   # Tools/build_temple_heroes.py imports this module for its kit
    manifest_path = OUT / 'manifest.json'
    manifest = json.loads(manifest_path.read_text(encoding='utf-8')) if manifest_path.exists() else {'npcs': {}}
    manifest['generator'] = 'Tools/build_npc_humans.py'
    manifest['mpfb'] = '2.0.17'
    manifest['skeleton'] = 'game_engine (MPFB): 53 bones, Unreal mannequin names, three bones per finger'
    for name, spec in SPEC.items():
        if ONLY and name not in ONLY: continue
        extra = None
        if name == 'Tiefling':   # his horns, cloak and girdle
            sys.path.insert(0, str(Path(__file__).resolve().parent))
            import npc_tiefling
            extra = lambda info, slots, hide: npc_tiefling.gear(_types.SimpleNamespace(**globals()), info, slots, hide)
        manifest['npcs'][name] = build(name, spec, extra)
    OUT.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(json.dumps(manifest, indent=1) + '\n', encoding='utf-8')
    print('CHUCK_HUMANS_READY', sorted(manifest['npcs']))
