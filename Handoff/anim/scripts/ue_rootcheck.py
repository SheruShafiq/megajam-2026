# Editor Python. ARGS: {"anims": ["/Game/...", ...]}
# Root bone and pelvis travel over the clip, and the clip's root-motion flags.
import unreal

out = {}
for path in ARGS["anims"]:
    anim = unreal.EditorAssetLibrary.load_asset(path)
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    rows = []
    for t in (0.0, length / 2, length):
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
        g = lambda b, s: unreal.AnimPoseExtensions.get_bone_pose(pose, b, s).translation
        r, p = g("root", unreal.AnimPoseSpaces.WORLD), g("pelvis", unreal.AnimPoseSpaces.WORLD)
        rows.append([round(t, 2), [round(r.x, 1), round(r.y, 1)], [round(p.x, 1), round(p.y, 1), round(p.z, 1)]])
    out[path.rsplit("/", 1)[1]] = {
        "rows (t, root xy, pelvis xyz)": rows,
        "enable_root_motion": anim.get_editor_property("enable_root_motion"),
        "force_root_lock": anim.get_editor_property("force_root_lock"),
    }
out
