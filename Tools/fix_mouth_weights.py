"""Blender 4.5.14 + MPFB: mend the lips of people already built (Claude, 2026-12-31).

blender --background --python Tools/fix_mouth_weights.py [-- Name ...] [--check]

Tools/build_npc_humans.py's add_face_rig used to sort the lips' vertices into upper and lower by height and normal;
single ones fell on the wrong side and hung flaps of skin across an open mouth (or, on the centaur, kept it shut). It
now goes by the mesh itself. Rebuilding everyone would also carry over whatever else the kit has changed since each was
made, so this corrects only the jaw's and head's skin weights on the body ('Human') inside each existing
SK_<Name>.fbx; everything else in the file is written back as it was. The kit makes each face again up to its face rig
(the same spec) and the weights are carried over by position, lined up on the upper lids.
Then Tools/import_mouth_weights.py brings the meshes into Unreal. Running it twice changes nothing more.
"""
from pathlib import Path
import array, importlib.util, json, os, sys, traceback
import numpy as np
from mathutils import Vector
from mathutils.kdtree import KDTree

ROOT = Path(__file__).resolve().parents[1]
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
CHECK, WANT = '--check' in ARGS, {a for a in ARGS if not a.startswith('--')}
sys.argv = sys.argv[:1]
_s = importlib.util.spec_from_file_location('fey_trio', ROOT / 'Tools/build_fey_trio.py')   # (its kit is the humans', with the expression targets)
_m = importlib.util.module_from_spec(_s); _s.loader.exec_module(_m); kit = _m.kit
from io_scene_fbx import data_types, parse_fbx, encode_bin  # noqa: E402

SETS = (('SourceAssets/NPCs/humans.json', 'SourceAssets/NPCs/Humans'), ('SourceAssets/NPCs/Fey/trio.json', 'SourceAssets/NPCs/Fey'),
        ('SourceAssets/Heroes/heroes.json', 'SourceAssets/Heroes'))
GROUPS = ('jaw', 'lid_upper_l', 'lid_upper_r')


class Made(Exception): pass


_rig = kit.add_face_rig
def record(info, parts, *a, **k):
    _rig(info, parts, *a, **k)
    names = {g.index: g.name for g in info.obj.vertex_groups}
    out = {g: {} for g in GROUPS}
    for v in info.obj.data.vertices:
        for e in v.groups:
            if names[e.group] in out: out[names[e.group]][v.index] = e.weight
    raise Made([tuple(c) for c in info.co], out)
kit.add_face_rig = record


def child(e, name): return next((c for c in e.elems if c.id == name), None)


def body_clusters(root):
    """The 'Human' geometry's vertices, and its skin's clusters by bone name."""
    objs, links = child(root, b'Objects'), child(root, b'Connections')
    by_id = {o.props[0]: o for o in objs.elems if o.props}
    under = {}
    for c in links.elems: under.setdefault(c.props[2], []).append(c.props[1])
    name = lambda o: o.props[1].split(b'\0')[0].decode()
    model = next(i for i, o in by_id.items() if o.id == b'Model' and name(o) == 'Human')
    geo = next(by_id[i] for i in under[model] if i in by_id and by_id[i].id == b'Geometry')
    skin = next(by_id[i] for i in under[geo.props[0]] if by_id[i].id == b'Deformer' and by_id[i].props[2] == b'Skin')
    out = {}
    for i in under[skin.props[0]]:
        bone = next(by_id[j] for j in under[i] if by_id[j].id == b'Model')
        out[name(bone)] = by_id[i]
    return np.array(child(geo, b'Vertices').props[0], float).reshape(-1, 3), out


def weights(cluster):
    i, w = child(cluster, b'Indexes'), child(cluster, b'Weights')
    return dict(zip(i.props[0], w.props[0])) if i else {}


def put(cluster, table):
    keys = sorted(table)
    child(cluster, b'Indexes').props[0] = array.array(data_types.ARRAY_INT32, keys); child(cluster, b'Weights').props[0] = array.array(data_types.ARRAY_FLOAT64, [table[k] for k in keys])


ADD = {'Y': 'add_int16', 'Z': 'add_int8', 'B': 'add_bool', 'C': 'add_char', 'I': 'add_int32', 'F': 'add_float32', 'D': 'add_float64', 'L': 'add_int64', 'R': 'add_bytes', 'S': 'add_string',
       'i': 'add_int32_array', 'l': 'add_int64_array', 'f': 'add_float32_array', 'd': 'add_float64_array', 'b': 'add_bool_array', 'c': 'add_byte_array'}
def encode(e):
    out = encode_bin.FBXElem(e.id)
    for kind, v in zip(e.props_type, e.props): getattr(out, ADD[chr(kind)])(v)
    out.elems = [encode(c) for c in e.elems]
    return out


def lined_up(rec, lids_rec, verts, clusters):
    """Rec's positions in the file's space: the two upper lids' weighted centres give scale, place and which way
    he faces (both stand upright)."""
    a = [sum((np.array(rec[i]) * w for i, w in lids_rec[g].items()), np.zeros(3)) / sum(lids_rec[g].values()) for g in GROUPS[1:]]
    b = []
    for g in GROUPS[1:]:
        t = weights(clusters[g]); b.append(sum((verts[i] * w for i, w in t.items()), np.zeros(3)) / sum(t.values()))
    k = np.linalg.norm(b[1] - b[0]) / np.linalg.norm(a[1] - a[0])
    def frame(p):
        x = p[1] - p[0]; x[2] = 0.; x = x / np.linalg.norm(x); return np.array([x, np.cross((0., 0., 1.), x), (0., 0., 1.)])
    return (np.array(rec) - (a[0] + a[1]) / 2) @ frame(a).T @ frame(b) * k + (b[0] + b[1]) / 2, k


def mend(name, spec, path):
    try: kit.build(name, spec); raise RuntimeError(name + ': no face rig')
    except Made as m: rec, table = m.args
    root, version = parse_fbx.parse(str(path))
    verts, clusters = body_clusters(root)
    at, k = lined_up(rec, table, verts, clusters)
    tree = KDTree(len(at))
    for i, c in enumerate(at): tree.insert(Vector(c), i)
    tree.balance()
    jaw, head = weights(clusters['jaw']), weights(clusters['head'])
    lids = [weights(clusters[g]) for g in GROUPS[1:]]
    changed, worst = 0, 0.
    area = np.array([at[i] for i in table['jaw']]); lo, hi = area.min(0) - .01 * k, area.max(0) + .01 * k
    for i, p in enumerate(verts):
        was = jaw.get(i, 0.); room = was + head.get(i, 0.)
        if room < .5 or not (was or ((p > lo).all() and (p < hi).all())): continue   # only skin the head and jaw carry
        _, j, d = tree.find(Vector(p)); worst = max(worst, d / k)
        now = table['jaw'].get(j, 0.) * room
        if abs(now - was) < .002: continue
        changed += 1
        if now > 1e-4: jaw[i] = now
        else: jaw.pop(i, None)
        if room - now > 1e-4: head[i] = room - now
        else: head.pop(i, None)
    print(f'CHUCK_MOUTH_WEIGHTS {name} changed={changed} fit_mm={worst * 1000:.2f} scale={k:.3f} verts={len(verts)}/{len(at)}')
    if worst > .004: raise RuntimeError(f'{name}: the face made again does not match the file')
    if CHECK or not changed: return
    put(clusters['jaw'], jaw); put(clusters['head'], head)
    new = path.with_suffix('.new'); encode_bin.write(str(new), encode(root), version); os.replace(new, path)   # (never half a file)


failed = []
for specs, folder in SETS:
    found = json.loads((ROOT / specs).read_text(encoding='utf-8'))
    for name, spec in (found.get('npcs') or {'Hero' + k: v for k, v in found['heroes'].items()}).items():
        path = ROOT / folder / name / f'SK_{name}.fbx'
        if (WANT and name not in WANT) or not spec.get('face') or not path.exists(): continue
        try: mend(name, spec, path)
        except Exception as e: failed.append(name); traceback.print_exc(); print(f'CHUCK_MOUTH_WEIGHTS_FAILED {name} {type(e).__name__}: {e}')
print('CHUCK_MOUTH_WEIGHTS_DONE failed=', failed)
