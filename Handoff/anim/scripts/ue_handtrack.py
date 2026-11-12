# Editor Python. ARGS: {"anims": ["/Game/Anim/Wife/A_Heavy", ...], "hand": "hand_r"}
# Reads the sword hand through each clip at 60 samples a second and finds:
#   t_raised: the highest point of the hand before its fastest movement (the top of the wind-up),
#   t_land:   where that fast movement ends (speed falls under a third of its peak),
#   peak speed of the hand (m/s): how hard the blow reads.
import unreal

out = {}
for path in ARGS["anims"]:
    anim = unreal.EditorAssetLibrary.load_asset(path)
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    n = max(int(length * 60), 2)
    track = []
    for i in range(n + 1):
        t = length * i / n
        p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
        v = unreal.AnimPoseExtensions.get_bone_pose(p, ARGS.get("hand", "hand_r"), unreal.AnimPoseSpaces.WORLD).translation
        track.append((t, v))
    speeds = []
    for i in range(1, len(track)):
        (t0, a), (t1, b) = track[i - 1], track[i]
        speeds.append((t1, ((b.x - a.x) ** 2 + (b.y - a.y) ** 2 + (b.z - a.z) ** 2) ** 0.5 / 100.0 / (t1 - t0)))
    k = max(range(len(speeds)), key=lambda i: speeds[i][1])
    peak_t, peak = speeds[k]
    j = k
    while j + 1 < len(speeds) and speeds[j][1] > peak / 3:
        j += 1
    t_land = speeds[j][0]
    before = [(t, v.z) for t, v in track if t <= peak_t]
    t_raised, top = max(before, key=lambda x: x[1])
    out[path.rsplit("/", 1)[1]] = {"length": round(length, 2), "t_raised": round(t_raised, 2), "hand_top_cm": round(top, 1),
                                    "peak_speed_m_s": round(peak, 1), "at": round(peak_t, 2), "t_land": round(t_land, 2),
                                    "swing_s": round(t_land - t_raised, 2)}
out
