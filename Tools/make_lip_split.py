"""Blender 4.5.14 + MPFB 2.0.17: which lip each vertex round the mouth belongs to (Claude, 2026-12-31).

blender --background --python Tools/make_lip_split.py  ->  SourceAssets/NPCs/lip_split.json

Every person the kit makes keeps MakeHuman's base mesh's vertex numbers, and MakeHuman's own 'mouth-open' expression (CC0)
says how far each of them goes with the lower jaw: the upper lip stays, the lower lip drops 3 cm, and nothing lies between
the two where they meet; toward the corners it fades. `jaw` holds that share (0 to 1) for the vertices round the mouth,
`meet` the ones on either side of the parting. Tools/build_npc_humans.py (add_face_rig) and Tools/fix_mouth_weights.py use it.
"""
from pathlib import Path
import gzip, json
import numpy as np
import bl_ext.user_default.mpfb as mpfb

ROOT = Path(__file__).resolve().parents[1]
DATA = Path(mpfb.__file__).parent / 'data'
BODY = 13380   # (the helpers' vertices follow the body's)
at, faces = [], []
for l in open(DATA / '3dobjs/base.obj'):   # decimetres, y up, z forward
    if l.startswith('v '): at.append([float(x) for x in l.split()[1:4]])
    elif l.startswith('f '): faces.append([int(p.split('/')[0]) - 1 for p in l.split()[1:]])
at = np.array(at); drop = np.zeros(len(at))
for l in gzip.open(DATA / 'targets/expression/units/caucasian/mouth-open.target.gz', 'rt'):
    if l.strip() and not l.startswith('#'): i, _, y, _ = l.split()[:4]; drop[int(i)] = -float(y)
full = drop[:BODY].max()
# The parting: across each lip's front, column by column out to the corners, the upper lip's lowest vertex and the lower
# lip's highest (the two are joined only at the corners).
lips = [i for i in range(BODY) if abs(at[i][1] - 6.6) < .15 and at[i][2] > 1.3]
meet = []
for x in np.arange(0., .25, .03):
    col = [i for i in lips if abs(abs(at[i][0]) - x) < .02]
    col = [i for i in col if at[i][2] > max(at[j][2] for j in col) - .1]
    up, low = [i for i in col if drop[i] < .15 * full], [i for i in col if drop[i] > .7 * full]
    if up and low: meet += [min(up, key=lambda i: at[i][1]), max(low, key=lambda i: at[i][1])]
parted = [i for f in faces for a, b in zip(f, f[1:] + f[:1]) if max(a, b) < BODY and abs(drop[a] - drop[b]) > .3 * full for i in (a, b) if i in lips and abs(at[i][1] - 6.63) < .025]
meet = sorted(set(meet) | {max(parted, key=lambda i: s * at[i][0]) for s in (-1, 1)})
line = sorted((abs(at[i][0]), at[i][1]) for i in meet); wide = line[-1][0]
near = lambda i: min(line, key=lambda p: abs(p[0] - abs(at[i][0])))[1]
share = np.clip((drop / full - .25) / .5, 0., 1.)
jaw = {i: round(float(share[i]), 3) for i in range(BODY) if at[i][2] > 1.3 and abs(at[i][0]) < 1.2 * wide and abs(at[i][1] - near(i)) < .2}
(ROOT / 'SourceAssets/NPCs/lip_split.json').write_text(json.dumps({'jaw': jaw, 'meet': meet}) + '\n', encoding='utf-8', newline='\n')
print('CHUCK_LIP_SPLIT', len(jaw), 'upper', sum(v == 0 for v in jaw.values()), 'lower', sum(v == 1 for v in jaw.values()), 'meet', len(meet), 'half width cm', wide * 10, [(round(x, 2), round(y, 2)) for x, y in line])
