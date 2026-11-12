# Editor Python. ARGS: {"body": "Accused", "clips": ["Walk_F", ...]}
# For each clip: root motion carried by the root bone (start to end), and the ground speed implied by the
# planted foot (in an in-place cycle the foot on the ground slides backward at the walking speed).
import unreal

out = {}
space = unreal.AnimPoseSpaces.WORLD
for clip in ARGS["clips"]:
    anim = unreal.EditorAssetLibrary.load_asset("/Game/Anim/%s/A_%s" % (ARGS["body"], clip))
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    n = 90
    samples = []
    for i in range(n + 1):
        t = length * i / n
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
        g = lambda b: unreal.AnimPoseExtensions.get_bone_pose(pose, b, space).translation
        samples.append((t, g("root"), g("ball_l"), g("ball_r")))
    r0, r1 = samples[0][1], samples[-1][1]
    speeds = []
    for k in range(n):
        (t0, _, l0, rr0), (t1, _, l1, rr1) = samples[k], samples[k + 1]
        dt = t1 - t0
        for a, b in ((l0, l1), (rr0, rr1)):
            if min(a.z, b.z) < 7.0 and dt > 0:  # on the ground
                speeds.append(((b.x - a.x) ** 2 + (b.y - a.y) ** 2) ** 0.5 / dt)
    speeds.sort()
    out[clip] = {"length": round(length, 2), "root_moves_cm": [round(r1.x - r0.x, 1), round(r1.y - r0.y, 1), round(r1.z - r0.z, 1)],
                 "planted_foot_speed_cm_s": round(speeds[len(speeds) // 2], 0) if speeds else None}
out
