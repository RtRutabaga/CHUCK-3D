"""Blender 4.5.14: retarget the CMU idle / talk takes (Tools/Fetch-CMUMocap.ps1)
onto the humans' shared skeleton (MPFB game_engine; bones mapped by name, TAKE).

blender --background --python Tools/build_npc_mocap.py
  -> SourceAssets/NPCs/Humans/Anim/AS_Human_<Clip>.fbx (30 fps, looping; carries the worker's mesh for its bind pose)

The rig is read from the dock worker's FBX (the skeleton every human shares).
Each take's first frame is a T-pose (added by the BVH conversion); the rig's
A-pose is first aimed joint by joint onto that T-pose, so that from then on
every bone can follow the take's change of world rotation:
    rig(f) = take(f) * take(T)^-1 * rig(T)
The take is turned to face the rig's way; drift is removed (the clip's mean
facing and mean position become the NPC's own), the hips keep their small
movements at the rig's scale, and the last second is blended into the first
so the clip loops. The runtime (ADockNPC) applies the clip as changes of
rotation from this rig's rest, so it fits every body on the skeleton.
"""
from pathlib import Path
import json
import os
import math
import sys
import bpy
from mathutils import Quaternion, Vector

ROOT = Path(__file__).resolve().parents[1]
TAKES = ROOT / 'SourceAssets/Mocap/CMU'
OUT = Path(os.environ['CHUCK_MOCAP_OUT']) if os.environ.get('CHUCK_MOCAP_OUT') else ROOT / 'SourceAssets/NPCs/Humans/Anim'   # (auditions: elsewhere)
RIG_FBX = ROOT / 'SourceAssets/NPCs/Humans/DockWorker/SK_DockWorker.fbx'
FPS = 30
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
REVIEW = argv[argv.index('--review') + 1] if '--review' in argv else None
# Tools/build_temple_skeleton.py imports this module and points these at its own rig and folder.
PREFIX = 'AS_Human_'
RESTYLE = ()     # (2026-12-23) clips of another builder (the skeleton's) that take STYLE all the same
GROUND = ()      # bones whose lowest point over a clip is put back at their rest height (takes whose T-pose stood higher)
AFTER = None     # called as AFTER(clip, rig, frames) while the clip is on the rig (measurements)
LOOP = 30            # frames blended across the loop seam (1 s)
CLIPS = {            # clip: (take, seconds to skip after the T-pose, seconds to keep or None, loops)
    'StandHip': ('111_28', 1.0, None, True),     # weight on one leg, a hand to the hip
    'StandLook': ('77_02', 1.0, None, True),     # standing, looking about
    'Talk': ('18_08', 1.0, None, True),          # explaining with the hands
    'React': ('79_73', 1.4, 2.0, False),         # scratched by the rat: hands to the chest, a lean back, a small shift of the feet
    # The sewer zombie (user 2026-10-03), an old man's carriage: hunched,
    # knees bent. The walk is in place (the runtime moves it at the clip's
    # own speed); the collapse is a lay-down played fast (ADockNPC).
    'ZombieIdle': ('137_33', .3, 1.8, True),     # "Old Man Walk" before he sets off: stooped, swaying
    # (137_32 "Old Man Wait" leans on its knees: catching its breath, not dead)
    'ZombieWalk': ('137_33', 2.5, 6.0, 'walk'),  # "Old Man Walk": a slow, bent-kneed shuffle
    'ZombieFall': ('113_08', 1.0, 4.5, False),   # "Lay down": knees go, down onto the floor, flat on its back
    # (cut at 2.6 s it was still propped on its elbows, as if getting up; 111_12 "Lay down" ends sitting)
    # Tried and dropped for the zombie: 104_41 ZombieWalk (arms out), 91_24
    # HurtLegWalk, 104_13 StumbleWalk, 90_16 "fall on face" (a dive).
    # The pirate crew (Claude, 2026-11-02; docs/SHIP.md, milestone 3): a loose, rolling drunk's sway for the
    # deck hands' idle (the runtime lays their beat-locked performances on top), and the chef's jog after the rat.
    'DrunkSway': ('137_15', 2.0, 12.0, True),    # "Drunk Wait": swaying on the spot, weight rolling between the feet
    'Jog': ('16_35', .3, None, 'walk'),          # "run/jog": one stride cycle, in place (the runtime moves him at its speed)
    # The day city (Claude, 2026-12-13): the lady in red's patrol and the Animal Control men's rounds. "stiff walk" (the
    # skeletons' take): upright, even steps; the legs and hips are the take's, the arms, neck and head
    # (held rigid and looking down in it) are laid on by style_walk below.
    # (2026-12-16, the user: "overly ridged and their feet stick up") now ordinary walks, auditioned against eight others
    # (the Try clips below): 16_15 "walk", upright and easy; 08_04 "slow walk", looser, for the lady in red. Their own hips,
    # back, arms and head; the stance and the feet (`lift`) set by style_walk. Dropped: 07_01 (a hand to the belly), 08_01 and
    # 02_01 (head tipped up), 35_01 (stiffer knees), 93_07 (2.4 m/s), 104_19 (drifts), 137_24 (dances), 82_08 (mostly standing).
    'Walk': ('16_15', .5, None, 'walk'),
    'WalkLady': ('08_04', .5, None, 'walk'),
    # (2026-12-16) auditions for an ordinary walk (built only when named, into CHUCK_MOCAP_OUT)
    **{f'Try{t}': (t, .5, None, 'walk') for t in ('07_01', '08_01', '16_15', '35_01', '02_01', '08_04', '93_07', '104_19', '137_24', '82_08')},
    # Tried for the crew and dropped: 137_13 "Drunk Coffee Mug" (wanders), 02_07-09 "swordplay" (flailing, not
    # fencing), 93_06 "lindyHop2" (crouched swing dance, not a jig), 142_08, 79_69 (walk about), 09_01 (sprint).
    # Tried and dropped: 140_06/07 "Idle" (a crouched ready stance), 113_21
    # "Standing still" (head tipped far back), 141_20 "Waiting" (fidgety, 5 s),
    # 76_06 "avoid stepping on something" (a cartoonish hop with flailing arms).
}
# The humans' rig (MPFB game_engine, Unreal mannequin names) -> the CMU take's
# bone. Bones with no take bone (the root, every finger: CMU has no finger
# motion worth using) follow their parent; the runtime poses the fingers.
TAKE = {'pelvis': 'Hips', 'spine_01': 'LowerBack', 'spine_02': 'Spine', 'spine_03': 'Spine1', 'neck_01': 'Neck', 'head': 'Head'}
for side, Side in (('l', 'Left'), ('r', 'Right')):
    TAKE.update({f'clavicle_{side}': f'{Side}Shoulder', f'upperarm_{side}': f'{Side}Arm', f'lowerarm_{side}': f'{Side}ForeArm',
                 f'hand_{side}': f'{Side}Hand', f'thigh_{side}': f'{Side}UpLeg', f'calf_{side}': f'{Side}Leg',
                 f'foot_{side}': f'{Side}Foot', f'ball_{side}': f'{Side}ToeBase'})
# Bones aimed at the reference: (rig child joint, take bone, take child joint).
# Only the limbs: the A-pose and the T-pose differ there. The spine, neck,
# head and collarbones keep this rig's own neutral carriage (MakeHuman's neck
# sits forward of the chest; forcing it onto CMU's straight neck tips the head
# back); the clip moves them from there. The hand aims at the middle finger
# (the take's FingerBase sits on its Hand joint, so its index joint is used).
AIM = {}
for side, Side in (('l', 'Left'), ('r', 'Right')):
    AIM.update({f'upperarm_{side}': (f'lowerarm_{side}', f'{Side}Arm', f'{Side}ForeArm'),
                f'lowerarm_{side}': (f'hand_{side}', f'{Side}ForeArm', f'{Side}Hand'),
                f'hand_{side}': (f'middle_01_{side}', f'{Side}Hand', f'{Side}HandIndex1'),
                f'thigh_{side}': (f'calf_{side}', f'{Side}UpLeg', f'{Side}Leg'),
                f'calf_{side}': (f'foot_{side}', f'{Side}Leg', f'{Side}Foot'),
                f'foot_{side}': (f'ball_{side}', f'{Side}Foot', f'{Side}ToeBase')})
FBX = dict(apply_unit_scale=True, axis_forward='-Y', axis_up='Z', add_leaf_bones=False, primary_bone_axis='Y',
           secondary_bone_axis='X', use_armature_deform_only=False, bake_anim=True, bake_anim_use_all_actions=False,
           bake_anim_use_nla_strips=False, bake_anim_step=1., bake_anim_simplify_factor=0., bake_anim_force_startend_keying=True)


def clear():
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
    for block in (bpy.data.actions, bpy.data.armatures, bpy.data.meshes):
        for item in list(block): block.remove(item)


def load_rig():
    bpy.ops.import_scene.fbx(filepath=str(RIG_FBX), automatic_bone_orientation=False, ignore_leaf_bones=False)
    rig = next(o for o in bpy.context.scene.objects if o.type == 'ARMATURE')
    return rig   # its skinned meshes stay: they give each clip's FBX a bind pose


def world_rest(arm):
    """World rotation and head position of each bone at rest."""
    _, q, _ = arm.matrix_world.decompose()
    return ({b.name: q @ b.matrix_local.to_quaternion() for b in arm.data.bones},
            {b.name: arm.matrix_world @ b.head_local for b in arm.data.bones})


def world_pose(arm):
    _, q, _ = arm.matrix_world.decompose()
    return ({p.name: q @ p.matrix.to_quaternion() for p in arm.pose.bones},
            {p.name: arm.matrix_world @ p.head for p in arm.pose.bones})


def lateral(heads, left, right):
    v = heads[right] - heads[left]; v.z = 0
    return v.normalized()


def yaw_between(a, b):
    """Rotation about Z taking horizontal direction a onto b."""
    return Quaternion((0, 0, 1), math.atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y))


# `stance`: each ankle's mean distance out from under its own hip, as a share of the leg (the take's legs go wide on this rig)
STYLE = {**{f'Try{t}': dict(own=True) for t in ('07_01', '08_01', '16_15', '35_01', '02_01', '08_04', '93_07', '104_19', '137_24', '82_08')},
         'Walk': dict(own=True, stance=-.035),
         'WalkLady': dict(own=True, stance=-.06)}


def style_walk(frames, rest, heads, swing=0., elbow=0., out=0., roll=0., shift=0., chin=0., stance=-.035, lift=.4, push=.8, own=False):
    """Relaxed arms, a level head and a sway of the hips over the take's legs: the arms swing against the legs (by the
    thighs' own angle, so they keep step), the forearms a little bent and bending more as they come forward, the pelvis
    dips toward the swinging leg, the spine carries the shoulders back level."""
    up = Vector((0, 0, 1)); right = lateral(heads, 'thigh_l', 'thigh_r')
    fwd = heads['ball_l'] - heads['foot_l']; fwd.z = 0; fwd = (fwd - right * fwd.dot(right)).normalized()
    def along(pose, bone, child):
        return pose[bone] @ rest[bone].inverted() @ (heads[child] - heads[bone]).normalized()
    lead = [math.degrees(math.asin(max(-1., min(1., along(p, 'thigh_r', 'calf_r').dot(fwd))))
                         - math.asin(max(-1., min(1., along(p, 'thigh_l', 'calf_l').dot(fwd))))) for p, _ in frames]
    top = max(abs(x) for x in lead) or 1.
    n = len(lead)
    lead = [sum(lead[(i + k) % n] for k in range(-2, 3)) / 5 / top for i in range(n)]   # -1..1: the right leg ahead
    side_up = [(lead[(i + 3) % n] - lead[(i - 3) % n]) for i in range(n)]                # + while the right leg swings through
    peak = max(abs(x) for x in side_up) or 1.
    # The legs brought in under him: each turned about the way he goes by as much as its ankle's mean place asks, the feet
    # kept level and their toes brought round to point ahead (a little out).
    narrow, toes = {}, {}
    for s, o in (('l', -right), ('r', right)):
        a, b = (heads[f'calf_{s}'] - heads[f'thigh_{s}']).length, (heads[f'foot_{s}'] - heads[f'calf_{s}']).length
        legs = [along(p, f'thigh_{s}', f'calf_{s}') * a + along(p, f'calf_{s}', f'foot_{s}') * b for p, _ in frames]
        now = sum(math.atan2(v.dot(o), -v.dot(up)) for v in legs) / n
        turn_in = now - math.asin(stance)
        q = Quaternion(fwd, turn_in)
        down = -up
        if (q @ o).dot(up) > 0: q = q.inverted()      # (the way round that brings the leg in)
        if (q @ down).dot(o) > 0: q = q.inverted()
        narrow[s] = q
        ahead = [along(p, f'foot_{s}', f'ball_{s}') for p, _ in frames]
        yaw = sum(math.atan2(v.dot(o), v.dot(fwd)) for v in ahead) / n - math.radians(5.)
        t = Quaternion(up, yaw)
        if abs(math.atan2((t @ fwd).dot(o), (t @ fwd).dot(fwd)) + yaw) > 1e-3: t = t.inverted()
        toes[s] = t
        print('CHUCK_WALK_STANCE', s, f'leg_out_deg={math.degrees(now):.1f}', f'turned_in={math.degrees(turn_in):.1f}', f'toe_out_deg={math.degrees(yaw) + 5.:.1f}')
    result = []
    for i, (pose, hips) in enumerate(frames):
        pose = dict(pose)
        for s in 'lr':
            for b in (f'thigh_{s}', f'calf_{s}'): pose[b] = narrow[s] @ pose[b]
            for b in (f'foot_{s}', f'ball_{s}'): pose[b] = toes[s] @ pose[b]
            # (2026-12-16, the user: "their feet stick up in a weird way") the take's toes-up at heel strike was ~30 deg past
            # the rest pitch: the foot's pitch from its rest is kept at `lift` when the toes come up and `push` when they go
            # down (the push-off), so the foot lands nearer flat and rolls onto the sole sooner
            d = along(pose, f'foot_{s}', f'ball_{s}'); r0 = (heads[f'ball_{s}'] - heads[f'foot_{s}']).normalized()
            p_rest, p_now = math.asin(max(-1., min(1., r0.dot(up)))), math.asin(max(-1., min(1., d.dot(up))))
            dev = p_now - p_rest; want = p_rest + dev * (lift if dev > 0 else push)
            h = (d - up * d.dot(up)).normalized()
            if h.length > .5:
                q = d.rotation_difference((h * math.cos(want) + up * math.sin(want)).normalized())
                for b in (f'foot_{s}', f'ball_{s}'): pose[b] = q @ pose[b]
        if own:   # (an ordinary walk take: its own hips, back, arms and head; only the legs' stance and the feet set here)
            result.append((pose, hips)); continue
        turn = Quaternion(up, 0.)
        dip = Quaternion(fwd, math.radians(roll * side_up[i] / peak))
        twist = Quaternion(up, math.radians(4. * lead[i]))          # the pelvis goes forward with the leading leg
        pose['pelvis'] = dip @ twist @ rest['pelvis']
        pose['spine_01'] = Quaternion(fwd, math.radians(.35 * roll * side_up[i] / peak)) @ rest['spine_01']
        back = Quaternion(up, math.radians(-3. * lead[i]))          # and the shoulders against it
        for b in ('spine_02', 'spine_03', 'clavicle_l', 'clavicle_r'): pose[b] = back @ rest[b]
        for b in ('neck_01', 'head'): pose[b] = Quaternion(right, math.radians(chin)) @ rest[b]
        for s, sgn in (('l', 1.), ('r', -1.)):
            a = math.radians(swing * sgn * lead[i] + 2.)            # the left arm forward with the right leg
            o = -right if s == 'l' else right
            d = (-up * math.cos(a) + fwd * math.sin(a) + o * math.sin(math.radians(out))).normalized()
            a2 = a + math.radians(elbow * (1. + .6 * sgn * lead[i]))
            d2 = (-up * math.cos(a2) + fwd * math.sin(a2) + o * math.sin(math.radians(out * .4))).normalized()
            for bone, child, want in ((f'upperarm_{s}', f'lowerarm_{s}', d), (f'lowerarm_{s}', f'hand_{s}', d2)):
                was = (heads[child] - heads[bone]).normalized()
                pose[bone] = was.rotation_difference(want) @ rest[bone]
            pose[f'hand_{s}'] = pose[f'lowerarm_{s}'] @ rest[f'lowerarm_{s}'].inverted() @ rest[f'hand_{s}']
            for b in pose:                                          # the fingers go with the hand
                if b.endswith('_' + s) and b.split('_')[0] in ('thumb', 'index', 'middle', 'ring', 'pinky'):
                    pose[b] = pose[f'hand_{s}'] @ rest[f'hand_{s}'].inverted() @ rest[b]
        result.append((pose, hips + right * (shift * .01 * side_up[i] / peak * -1.)))
    return result


def retarget(rig, clip, take, skip, keep, loops=True):
    bpy.ops.import_anim.bvh(filepath=str(TAKES / f'{take}.bvh'), axis_forward='-Z', axis_up='Y', rotate_mode='NATIVE',
                            update_scene_fps=False, update_scene_duration=False)
    bvh = bpy.context.object
    scene = bpy.context.scene
    start, end = int(bvh.animation_data.action.frame_range[0]), int(bvh.animation_data.action.frame_range[1])
    step = round(1. / (float(open(TAKES / f'{take}.bvh').read().split('Frame Time:')[1].split()[0]) * FPS))   # 120 fps -> every 4th
    # The reference: the take's T-pose (its first frame) and the rig aimed onto it.
    scene.frame_set(start)
    take_ref, take_heads = world_pose(bvh)
    rig_rest, rig_heads = world_rest(rig)
    turn = yaw_between(lateral(take_heads, 'LeftUpLeg', 'RightUpLeg'), lateral(rig_heads, 'thigh_l', 'thigh_r'))
    scale = ((rig_heads['pelvis'] - (rig_heads['foot_l'] + rig_heads['foot_r']) * .5).z /
             (take_heads['Hips'] - (take_heads['LeftFoot'] + take_heads['RightFoot']) * .5).z)
    order = sorted(rig.data.bones, key=lambda b: len(b.parent_recursive))   # parents first
    aimed = {}
    for b in order:
        D = aimed[b.parent.name] if b.parent else Quaternion()
        if b.name in AIM:
            child, tb, tc = AIM[b.name]
            if (rig_heads[child] - rig_heads[b.name]).length > 1e-5 and (take_heads[tc] - take_heads[tb]).length > 1e-5:
                now = D @ (rig_heads[child] - rig_heads[b.name]).normalized()
                want = turn @ (take_heads[tc] - take_heads[tb]).normalized()
                D = now.rotation_difference(want) @ D
        aimed[b.name] = D
    rig_T = {n: aimed[n] @ rig_rest[n] for n in aimed}
    # Every kept frame, as world rotations and hip offsets for the rig.
    first = start + max(1, round(skip * 120))
    last = end if keep is None else min(end, first + round(keep * 120))
    frames = []
    for f in range(first, last + 1, step):
        scene.frame_set(f)
        rots, heads = world_pose(bvh)
        change = {}   # each rig bone's change of world rotation since the T-pose
        for b in order:
            t = TAKE.get(b.name)
            change[b.name] = (turn @ rots[t] @ take_ref[t].inverted() @ turn.inverted() if t
                              else (change[b.parent.name] if b.parent else Quaternion()))
        pose = {n: change[n] @ rig_T[n] for n in rig_T}
        hips = turn @ (heads['Hips'] - take_heads['Hips']) * scale
        facing = turn @ lateral(heads, 'LeftUpLeg', 'RightUpLeg')
        frames.append((pose, hips, facing))
    # Remove drift: the clip's mean facing and mean ground position are the NPC's own.
    mean_side = sum((fr[2] for fr in frames), Vector()).normalized()
    unturn = yaw_between(mean_side, lateral(rig_heads, 'thigh_l', 'thigh_r'))
    centre = sum((unturn @ fr[1] for fr in frames), Vector()) / len(frames); centre.z = 0
    frames = [({n: unturn @ q for n, q in pose.items()}, unturn @ hips - centre) for pose, hips, _ in frames]
    speed = 0.
    if loops == 'walk':
        # In place: take out the steady travel (a least-squares line through
        # the hips); the runtime moves the NPC at this speed instead.
        k = len(frames); mid = (k - 1) / 2
        mean = sum((fr[1] for fr in frames), Vector()) / k
        slope = sum(((t - mid) * (fr[1] - mean) for t, fr in enumerate(frames)), Vector()) / sum((t - mid) ** 2 for t in range(k))
        slope.z = 0
        speed = slope.length * FPS * 100.
        frames = [(pose, hips - slope * (t - mid)) for t, (pose, hips) in enumerate(frames)]
        # Loop on a matching step: from at least 1.5 s on, the frame whose legs
        # best match the first (and room after it for the seam's blend).
        legs = ('thigh_l', 'thigh_r', 'calf_l', 'calf_r', 'foot_l', 'foot_r')
        def gap(a, b):
            return sum(min(a[n].rotation_difference(b[n]).angle, 2 * math.pi - a[n].rotation_difference(b[n]).angle) for n in legs)
        seam = 6
        lo = min(int(1.5 * FPS), len(frames) // 2)   # a short take (the jog's single stride) loops sooner
        best = min(range(lo, len(frames) - seam), key=lambda f: gap(frames[f][0], frames[0][0]))
        frames = frames[:best + seam]
        print('CHUCK_WALK_LOOP', clip, f'speed_cm_s={speed:.1f}', f'cycle_frames={best}', f'seam_error={gap(frames[best][0], frames[0][0]):.3f}')
    # Loop: the first second becomes a blend from the clip's end back into its
    # start. (A one-shot is kept as it is; the runtime blends it in and out.)
    n = (6 if loops == 'walk' else min(LOOP, len(frames) // 3)) if loops else 0
    m = len(frames) - n
    looped = []
    for f in range(m):
        if f < n:
            w = f / n
            a, b = frames[f + m], frames[f]
            looped.append(({k: a[0][k].slerp(b[0][k], w) for k in a[0]}, a[1].lerp(b[1], w)))
        else:
            looped.append(frames[f])
    bpy.data.objects.remove(bvh)
    if clip in STYLE and (PREFIX == 'AS_Human_' or clip in RESTYLE): looped = style_walk(looped, rig_rest, rig_heads, **STYLE[clip])
    # Keyframe the rig: world rotations -> each bone's own (basis) rotation.
    _, qobj, sobj = rig.matrix_world.decompose()
    rig.animation_data_create()
    action = bpy.data.actions.new(f'{PREFIX}{clip}'); rig.animation_data.action = action
    for p in rig.pose.bones:
        p.rotation_mode = 'QUATERNION'
    for i, (pose, hips) in enumerate(looped):
        arm_q = {k: qobj.inverted() @ v for k, v in pose.items()}
        for p in rig.pose.bones:
            b = p.bone
            rest = b.matrix_local.to_quaternion()
            if b.parent:
                rel = b.parent.matrix_local.to_quaternion().inverted() @ rest
                basis = rel.inverted() @ arm_q[b.parent.name].inverted() @ arm_q[b.name]
            else:
                basis = rest.inverted() @ arm_q[b.name]
                p.location = rest.inverted() @ (qobj.inverted() @ Vector(c / s for c, s in zip(hips, sobj)))
                p.keyframe_insert('location', frame=i + 1)
            p.rotation_quaternion = basis
            p.keyframe_insert('rotation_quaternion', frame=i + 1)
    scene.frame_start, scene.frame_end = 1, len(looped)
    if GROUND:
        mw = rig.matrix_world
        lows = []
        for i in range(len(looped)):
            scene.frame_set(i + 1)
            lows.append(min((mw @ rig.pose.bones[b].head).z for b in GROUND))
        low = min(lows)
        rest = min((mw @ rig.data.bones[b].head_local).z for b in GROUND)
        if abs(rest - low) > .005:
            root = next(p for p in rig.pose.bones if not p.parent)
            shift = root.bone.matrix_local.to_quaternion().inverted() @ (qobj.inverted() @ Vector((0, 0, (rest - low) / sobj.z)))
            for fc in action.fcurves:
                if fc.data_path == f'pose.bones["{root.name}"].location':
                    for k in fc.keyframe_points:
                        k.co[1] += shift[fc.array_index]; k.handle_left[1] += shift[fc.array_index]; k.handle_right[1] += shift[fc.array_index]
            print('CHUCK_CLIP_GROUNDED', clip, f'shift_cm={(rest - low) * 100:.1f}')
    OUT.mkdir(parents=True, exist_ok=True)
    # Exported with the worker's skinned meshes: without a skin there is no bind
    # pose and importers take the pose at export time as the rest.
    bpy.ops.object.select_all(action='DESELECT')
    for o in [rig] + [c for c in rig.children if c.type == 'MESH']: o.select_set(True)
    bpy.context.view_layer.objects.active = rig
    path = OUT / f'{PREFIX}{clip}.fbx'
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={'ARMATURE', 'MESH'}, **FBX)
    if REVIEW: review(clip, len(looped))
    if loops == 'walk' and (PREFIX == 'AS_Human_' or clip in RESTYLE):
        # How fast the planted foot goes back under him (the speed at which it does not skate).
        mw = rig.matrix_world; pos = []
        for i in range(len(looped)):
            scene.frame_set(i + 1); pos.append({b: mw @ rig.pose.bones[b].head for b in ('ball_l', 'ball_r')})
        v = sorted((pos[i][b] - pos[i - 1][b]).to_2d().length * FPS * 100. for i in range(1, len(pos)) for b in ('ball_l', 'ball_r')
                   if pos[i][b].z == min(pos[i].values(), key=lambda p: p.z).z)
        print('CHUCK_WALK_PLANT', clip, f'median={v[len(v) // 2]:.1f}', f'q1={v[len(v) // 4]:.1f}', f'q3={v[3 * len(v) // 4]:.1f}')
    if AFTER: AFTER(clip, rig, len(looped))
    rig.animation_data.action = None
    for p in rig.pose.bones:
        p.rotation_quaternion = Quaternion(); p.location = Vector()
    print('CHUCK_CLIP', clip, take, f'frames={len(looped)}', f'seconds={len(looped) / FPS:.1f}', f'scale={scale:.4f}')
    return {'fbx': f'Anim/{PREFIX}{clip}.fbx', 'take': take, 'frames': len(looped), 'fps': FPS, 'loops': bool(loops), 'speed_cm_s': round(speed, 1)}


def review(clip, frames):
    """The keyed rig itself (no FBX round trip), front three-quarter, at four times."""
    import os
    s = bpy.context.scene
    if 'Review' not in bpy.data.objects:
        cam = bpy.data.objects.new('Review', bpy.data.cameras.new('Review')); s.collection.objects.link(cam)
        cam.location = (4.2, -1.6, 1.0); cam.rotation_euler = (math.radians(88), 0, math.radians(69)); cam.data.lens = 50
        s.camera = cam; s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.light = 'STUDIO'
        s.render.resolution_x, s.render.resolution_y = 500, 700
    cam = bpy.data.objects['Review']
    if clip.startswith('Try'):   # (auditions: eight steps through the cycle from the side, two from the front three-quarter)
        for k in range(8):
            s.frame_set(1 + k * (frames - 1) // 8); cam.location = (0., -3.6, .75); cam.rotation_euler = (math.radians(90), 0, 0)
            s.render.filepath = os.path.join(REVIEW, f'{clip}_side{k}.png'); bpy.ops.render.render(write_still=True)
        cam.location = (4.2, -1.6, 1.0); cam.rotation_euler = (math.radians(88), 0, math.radians(69))
        for k in range(2):
            s.frame_set(1 + k * (frames - 1) // 4); s.render.filepath = os.path.join(REVIEW, f'{clip}_front{k}.png'); bpy.ops.render.render(write_still=True)
        return
    for k in range(4):
        f = 1 + k * (frames - 1) // 3 if not clip.startswith('Walk') else 1 + k * 7   # (a walk: a quarter cycle apart)
        s.frame_set(f); s.render.filepath = os.path.join(REVIEW, f'{clip}_{k}.png'); bpy.ops.render.render(write_still=True)



if __name__ == '__main__':
    clear()
    rig = load_rig()
    bpy.context.scene.render.fps, bpy.context.scene.render.fps_base = FPS, 1.   # after the import, which sets the file's rate
    manifest = {'generator': 'Tools/build_npc_mocap.py', 'source': 'SourceAssets/Mocap/CMU (CMU Graphics Lab Motion Capture Database)', 'clips': {}}
    only = [a for a in argv if a in CLIPS]   # `-- DrunkSway Jog`: just those, the others' files and entries kept
    if only and (OUT / 'manifest.json').exists(): manifest = json.loads((OUT / 'manifest.json').read_text(encoding='utf-8'))
    for clip, (take, skip, keep, loops) in CLIPS.items():
        if only and clip not in only: continue
        manifest['clips'][clip] = retarget(rig, clip, take, skip, keep, loops)
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=1) + '\n', encoding='utf-8')
    print('CHUCK_CLIPS_READY', sorted(manifest['clips']))
