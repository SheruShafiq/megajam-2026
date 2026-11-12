# Editor Python. ARGS: {"anim": "/Game/...", "bones": ["Hips", "Root"], "samples": 6}
# Where named bones are (component space, cm) at evenly spaced times: for checking a source clip's travel.
import unreal

anim = unreal.EditorAssetLibrary.load_asset(ARGS["anim"])
length = unreal.AnimationLibrary.get_sequence_length(anim)
n = ARGS.get("samples", 6)
skel = anim.get_editor_property("skeleton")
names = [str(x) for x in unreal.AnimPoseExtensions.get_bone_names(unreal.AnimPoseExtensions.get_reference_pose(skel))]
rows = []
for i in range(n):
    t = length * i / (n - 1)
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
    row = [round(t, 2)]
    for b in ARGS["bones"]:
        if b in names:
            v = unreal.AnimPoseExtensions.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD).translation
            row.append([b, round(v.x, 1), round(v.y, 1), round(v.z, 1)])
    rows.append(row)
{"bones_in_skeleton": names[:4], "rows": rows}
