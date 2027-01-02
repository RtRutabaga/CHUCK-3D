"""The lost tiefling's own pieces, for Tools/build_npc_humans.py (Claude, 2027-01-02; the user's picture: References/Chult/tiefling.png):
ram's horns from the temples, a long open cloak with a hood bunched round the neck, a rope girdle knotted at his left front.
gear(kit, info, slots, hide) -> [meshes], world space before the height scale (metres, front -Y)."""
import math
import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

V = Vector
step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(min(1., max(0., (x - a) / (b - a))))
WOOL = [.06, .032, .019]


def spline(points, n):
    """Catmull-Rom through the points, n samples."""
    P = [points[0] * 2 - points[1]] + points + [points[-1] * 2 - points[-2]]
    out = []
    for i in range(n):
        u = i / (n - 1) * (len(points) - 1); k = min(int(u), len(points) - 2); t = u - k
        a, b, c, d = P[k:k + 4]
        out.append(.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out


def solid(obj, thickness):
    bpy.context.view_layer.objects.active = obj
    m = obj.modifiers.new('Cloth', 'SOLIDIFY'); m.thickness = thickness; m.offset = 0.
    bpy.ops.object.modifier_apply(modifier=m.name)


def loft(kit, name, rows, material, closed, smooth=True):
    bm = bmesh.new()
    vs = [[bm.verts.new(p) for p in r] for r in rows]
    m = len(vs[0])
    for a, b in zip(vs, vs[1:]):
        for j in range(m if closed else m - 1): bm.faces.new((a[j], b[j], b[(j + 1) % m], a[(j + 1) % m]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = kit.new_object(name, bm); o.data.materials.append(material)
    for p in o.data.polygons: p.use_smooth = smooth
    return o


def gear(kit, info, slots, hide):
    rig = info.rig; parts = []
    L = 1. if info.shoulder.x > 0 else -1.   # his left
    def cloth(slot, fabric, tint):
        slots[slot] = {'type': 'fabric', 'fabric': fabric, 'tint': tint, 'tile_cm': kit.TILE_CM[fabric], 'gain': kit.fabric_gain(fabric, kit.CLOTH)}
        return kit.slot_material(slot)
    wool = cloth('Cloak', 'caban', WOOL); rope = cloth('Rope', 'rough_linen', [.36, .27, .14]); horn = cloth('Horn', 'brown_leather', [.15, .078, .034])
    tree = BVHTree.FromPolygons(info.co, [tuple(p.vertices) for p in info.obj.data.polygons])
    neck, waist, hips, eye = info.neck, info.waist_z, info.hips, info.eye_z

    # --- the horns: out of the temples, up over, down beside the face, the tips flicked out at the jaw
    bm = bmesh.new()
    for s in (1., -1.):
        root = tree.ray_cast(V((s * .2, -.3, eye + .12)), (V((0., info.head.y, eye + .07)) - V((s * .2, -.3, eye + .12))).normalized())[0]
        along = [(0., 0., 0.), (.022, .03, .004), (.058, .058, .016), (.1, .046, .03), (.126, -.004, .034), (.124, -.062, .026), (.118, -.108, .012), (.132, -.136, 0.), (.158, -.13, -.006), (.172, -.1, -.008)]
        path = spline([root + V((s * (x - .012), y + .008, z - .004)) for x, z, y in along], 120)
        prev = None; side = V((0., 1., 0.)); run = 0.
        for i, p in enumerate(path):
            t = i / 119; d = (path[min(i + 1, 119)] - path[max(i - 1, 0)]).normalized()
            side = (side - d * side.dot(d)).normalized(); up = d.cross(side)
            if i: run += (p - path[i - 1]).length
            r = .034 * (1 - t) ** .62 * (1 - .12 * t) + .0025
            groove = abs(math.sin(math.pi * run / (.0155 - .006 * t))) ** .45   # broad ridges, narrow grooves, closer toward the tip
            r *= .9 + .1 * groove
            ring = [bm.verts.new(p + side * math.cos(a) * r * 1.06 + up * math.sin(a) * r * .94) for a in (k * math.pi / 9 for k in range(18))]
            if prev:
                for k in range(18): bm.faces.new((prev[k], prev[(k + 1) % 18], ring[(k + 1) % 18], ring[k]))
            prev = ring
        bm.faces.new(prev)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = kit.new_object('horns', bm); o.data.materials.append(horn)
    for p in o.data.polygons: p.use_smooth = True
    kit.skin_to(o, rig, [{'head': 1.}] * len(o.data.vertices)); kit.box_uv(o, 30.); parts.append(o)

    pts, faces = [], []   # the robe and its skirt, to lay things on
    robe = [o for o in bpy.data.objects if o.name.split('.')[0] in ('skirt', 'robe') and o.type == 'MESH']
    for o in robe:
        k = len(pts); pts += [o.matrix_world @ v.co for v in o.data.vertices]; faces += [tuple(k + i for i in p.vertices) for p in o.data.polygons]
    over = BVHTree.FromPolygons(pts, faces)
    # --- the cloak: from under the shoulder cape (the kit's coat, cut at the chest) to just over the ground, open down the front, in folds that deepen toward the hem
    inner = []   # what it hangs over: his trunk, the robe's skirt
    for i, c in enumerate(info.co):
        if info.bone[i] in kit.Body.TORSO: inner.append(c)
    for o in robe:
        for v in o.data.vertices:
            c = o.matrix_world @ v.co
            if c.z < waist or (o.name.startswith('robe') and abs(c.x) < abs(info.shoulder.x) * .8): inner.append(c)
    mid = hips.y + .01; top, hem = waist + .265, info.floor + .11
    nz, na = 46, 97
    a0 = math.radians(34)   # the front edge, from straight ahead
    bands = [[c for c in inner if abs(c.z - (top + (hem - top) * k / (nz - 1))) < .03] for k in range(nz)]
    rows = []; last = [0.] * na
    for k in range(nz):
        u = k / (nz - 1); z = top + (hem - top) * u; row = []
        for j in range(na):
            w = j / (na - 1); open_ = a0 * (1 - .22 * u)
            a = -math.pi / 2 + open_ + (2 * math.pi - 2 * open_) * w
            d = V((math.cos(a), math.sin(a), 0.))
            far = max(((c.x * d.x + (c.y - mid) * d.y) for c in bands[k]), default=0.)
            low = max(0., (waist - .12 - z) / (waist - .12 - hem))
            under = step(waist + .2, waist + .06, z)   # 0: close against the robe, inside the cape; 1: hanging free
            hit = over.ray_cast(V((0., mid, z)), d)[0]
            close = min(far, (hit - V((0., mid, z))).length + .006 if hit else far) + .008
            r = close * (1 - under) + max(far + .03, last[j]) * under + .0016 * low
            last[j] = r
            fold = math.sin(11 * a + .8) * .6 + math.sin(17 * a + 2.) * .4
            row.append((r + .004 + (.006 * under + .02 * low) * (1 + fold), d, z, a))
        r = [x[0] for x in row]
        for _ in range(3): r = [r[0]] + [(r[j - 1] + 2 * r[j] + r[j + 1]) / 4 for j in range(1, na - 1)] + [r[-1]]
        rows.append([V((0., mid, z + .01 * math.sin(3 * a + 1.) * u ** 4)) + d * q for q, (_, d, z, a) in zip(r, row)])
    for _ in range(4):   # evenly down the cloth as well
        rows = [rows[0]] + [[V((p.x * .5 + (q.x + n.x) * .25, p.y * .5 + (q.y + n.y) * .25, p.z)) for p, q, n in zip(rows[k], rows[k - 1], rows[k + 1])] for k in range(1, nz - 1)] + [rows[-1]]
    o = loft(kit, 'cloak', rows, wool, False); solid(o, .007)
    J = {b: info.rig.matrix_world @ rig.data.bones[b].head_local for b in ('spine_01', 'spine_02', 'spine_03')}
    def trunk(c):
        if c.z <= waist: return kit.stride_weights(info, c)
        a, b = step(waist - .02, J['spine_02'].z, c.z), step(J['spine_02'].z, J['spine_03'].z + .05, c.z)
        return {'pelvis': (1 - a) * .6, 'spine_01': (1 - a) * .4, 'spine_02': a * (1 - b), 'spine_03': a * b}
    kit.skin_to(o, rig, [{b: w for b, w in trunk(o.matrix_world @ v.co).items() if w > 1e-3} for v in o.data.vertices]); kit.box_uv(o, kit.TILE_CM['caban']); parts.append(o)

    # --- the hood, down: a thick cowl round the neck, falling in two folds over the collarbones, the hood's bag behind
    nr = max(math.hypot(c.x, c.y - neck.y) for i, c in enumerate(info.co) if info.bone[i] == kit.Body.NECK and abs(c.z - (neck.z + .04)) < .015)
    n = 72; rows = []
    prof = [(.012, -.055), (.014, -.02), (.02, .006), (.034, .018), (.05, .01), (.062, -.012), (.06, -.03), (.07, -.036), (.088, -.05), (.102, -.074), (.108, -.1), (.1, -.114), (.085, -.11)]
    prof = [(p.x, p.y) for p in spline([V((x, z, 0)) for x, z in prof], 34)]
    for m, (dr, dz) in enumerate(prof):
        row = []; out = m / 33
        for j in range(n):
            a = 2 * math.pi * j / n; d = V((math.cos(a), math.sin(a), 0.)); front, back = max(0., -d.y), max(0., d.y)
            zt = neck.z + .05 + .02 * back - .085 * front ** 2.2
            ripple = .006 * math.sin(3 * a + 7 * out + 1.) + .004 * math.sin(7 * a - 5 * out)
            r = nr * (1 - .1 * front) + dr * (1 + .25 * back - .12 * front) + ripple * out
            p = V((0., neck.y, zt + dz * (1. + .35 * front ** 3) + ripple * .6)) + d * r
            got = tree.find_nearest(p)
            clear = .012 + .038 * step(8, 20, m)   # (eased out from the neck to over the cape)
            gap = (p - got[0]).dot(got[1]) if got[0] is not None else 1.
            if gap < clear: p = p + (d * .6 + V((0., 0., .8))) * (clear - gap) * step(2, 8, m)
            row.append(p)
        rows.append(row)
    o = loft(kit, 'cowl', rows, wool, True); solid(o, .006)
    kit.activate(o); s = o.modifiers.new('Ease', 'SMOOTH'); s.factor = .5; s.iterations = 9; bpy.ops.object.modifier_apply(modifier=s.name)
    kit.skin_from_body(o, info); kit.box_uv(o, kit.TILE_CM['caban']); parts.append(o)
    # the bag: hung from the cowl at the nape, flat against the back, its point low between the shoulder blades
    rows = []
    for k in range(25):
        u = k / 24; z = neck.z + .035 - .29 * u
        hit = tree.ray_cast(V((0., .6, z)), V((0., -1., 0.)))[0]; y0 = (hit.y if hit else neck.y + .08) + .05
        w = .125 * (1 + .25 * math.sin(u * math.pi)) * (1 - step(.45, 1.02, u)) + .004; deep = .05 * math.sin(math.pi * min(1., .25 + u * .8)) + .006
        rows.append([V((math.cos(a) * w, y0 + deep * (.35 + .65 * math.sin(a)) + .004 * math.sin(5 * a + 9 * u), z + .012 * math.cos(2 * a) * u)) for a in (2 * math.pi * j / 32 for j in range(32))])
    o = loft(kit, 'hood', rows, wool, True)
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free()
    kit.skin_to(o, rig, [{'spine_03': .85, 'neck_01': .15}] * len(o.data.vertices)); kit.box_uv(o, kit.TILE_CM['caban']); parts.append(o)

    # --- the girdle: two turns of rope over the robe, a knot at his left front, the ends down the skirt to his knee
    def on(a, z, off):
        d = V((math.cos(a), math.sin(a), 0.)); hit = over.ray_cast(V((0., hips.y, z)) + d * .6, -d)[0]
        return (hit if hit else V((0., hips.y, z)) + d * .15) + d * off
    def cord(path, r, turns, closed):
        """A laid rope: three strands wound about the path."""
        m = len(path); side = V((0., 0., 1.))
        for q in range(3):
            line = []
            for i, p in enumerate(path):
                d = (path[(i + 1) % m] - path[i - 1]) if closed else (path[min(i + 1, m - 1)] - path[max(i - 1, 0)]); d.normalize()
                if abs(d.z) > .8: side = V((0., -1., 0.))
                x = (side - d * side.dot(d)).normalized(); y = d.cross(x); a = 2 * math.pi * (turns * i / m + q / 3)
                line.append(p + (x * math.cos(a) + y * math.sin(a)) * r * .5)
            kit.tube(rb, line + ([line[0], line[1]] if closed else []), [r * .62] * (m + (2 if closed else 0)), sides=6)
    rb = bmesh.new(); z0 = waist - .02
    for dz in (.011, -.011): cord([on(2 * math.pi * i / 160, z0 + dz + .004 * math.sin(4 * math.pi * i / 160 + dz * 90), .011) for i in range(160)], .0115, 30, True)
    ka = -math.pi / 2 + L * .3; knot = on(ka, z0, .022)
    out = (knot - V((0., hips.y, z0))).normalized(); across = out.cross(V((0., 0., 1.)))
    for tilt in (.5, -.6): cord([knot + (across * math.cos(t) * .02 + V((0., 0., 1.)) * (math.sin(t) * .021 + math.cos(t) * tilt * .012) + out * (.008 * math.sin(2 * t))) for t in (2 * math.pi * i / 28 for i in range(28))], .0095, 5, True)
    for da, length in ((-.045, .27), (.075, .33)):
        cord([on(ka + L * da * min(1., i / 12), z0 - .012 - length * i / 50, .014 if i > 3 else .022) for i in range(51)], .0095, 11, False)
    o = kit.new_object('girdle', rb); o.data.materials.append(rope)
    for p in o.data.polygons: p.use_smooth = True
    kit.skin_to(o, rig, [{b: w for b, w in (kit.stride_weights(info, o.matrix_world @ v.co)).items() if w > 1e-3} for v in o.data.vertices]); kit.box_uv(o, 20.); parts.append(o)
    print('CHUCK_TIEFLING_GEAR', [(o.name, len(o.data.vertices)) for o in parts])
    return parts
