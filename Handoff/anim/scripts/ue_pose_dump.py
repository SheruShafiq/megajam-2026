# Editor Python (probe). ARGS: {"anim": "/Game/Anim/Accused/A_Dodge_R", "fps": 30}
# Every bone's component-space rotation (x, y, z, w) and position per frame, plus the reference pose and the parent of
# each bone: what mirror_clip.py needs to bake a left-right mirror outside the engine.
import unreal

anim = unreal.EditorAssetLibrary.load_asset(ARGS["anim"])
skel = anim.get_editor_property("skeleton")
ref = unreal.AnimPoseExtensions.get_reference_pose(skel)
names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(ref)]
W = unreal.AnimPoseSpaces.WORLD
parents = None   # the pose API has no parent lookup; mirror_clip.py reads parents from AsCharged/Poses/<body>_skeleton.json


def grab(pose):
    out = []
    for n in names:
        t = unreal.AnimPoseExtensions.get_bone_pose(pose, n, W)
        q, p = t.rotation, t.translation
        out.append([q.x, q.y, q.z, q.w, p.x, p.y, p.z])
    return out


length = unreal.AnimationLibrary.get_sequence_length(anim)
n = max(int(round(length * ARGS.get("fps", 30))), 1)
frames = [grab(unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length * i / n, unreal.AnimPoseEvaluationOptions())) for i in range(n + 1)]
{"names": names, "parents": parents, "ref": grab(ref), "frames": frames, "fps": ARGS.get("fps", 30), "length": length}
