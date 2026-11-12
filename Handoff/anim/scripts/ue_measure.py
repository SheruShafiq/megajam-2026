# Editor Python (probe project). ARGS: {"anim": "/Game/Anim/Accused/A_Idle", "samples": 12}
# Reads the clip's bones in component space at evenly spaced times (no level needed) and reports
# what can go wrong in a retarget: feet off or through the floor, hands inside the hips, the body sinking.
import unreal

anim = unreal.EditorAssetLibrary.load_asset(ARGS["anim"])
n = ARGS.get("samples", 12)
length = unreal.AnimationLibrary.get_sequence_length(anim)
opts = unreal.AnimPoseEvaluationOptions()
space = unreal.AnimPoseSpaces.WORLD
rows = []
ref = unreal.AnimPoseExtensions.get_reference_pose(anim.get_editor_property('skeleton'))
ref_low = min(unreal.AnimPoseExtensions.get_bone_pose(ref, b, space).translation.z for b in ['foot_l', 'foot_r', 'ball_l', 'ball_r'])
for i in range(n):
    t = length * i / max(n - 1, 1)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, opts)

    def p(b):
        return unreal.AnimPoseExtensions.get_bone_pose(pose, b, space).translation

    pel, hl, hr, tl, tr = p("pelvis"), p("hand_l"), p("hand_r"), p("thigh_l"), p("thigh_r")
    fl, fr, bl, br, head = p("foot_l"), p("foot_r"), p("ball_l"), p("ball_r"), p("head")

    def dist(a, b):
        return ((a.x - b.x) ** 2 + (a.y - b.y) ** 2 + (a.z - b.z) ** 2) ** 0.5

    rows.append({
        "t": round(t, 3),
        "pelvis_z": round(pel.z, 1), "head_z": round(head.z, 1),
        "lowest_foot_z": round(min(fl.z, fr.z, bl.z, br.z), 1),
        "hand_to_hip_l": round(min(dist(hl, pel), dist(hl, tl)), 1),
        "hand_to_hip_r": round(min(dist(hr, pel), dist(hr, tr)), 1),
    })
{"anim": ARGS["anim"], "rest_lowest_foot_z": round(ref_low, 1), "length": round(length, 3), "frames": unreal.AnimationLibrary.get_num_frames(anim), "rows": rows}

