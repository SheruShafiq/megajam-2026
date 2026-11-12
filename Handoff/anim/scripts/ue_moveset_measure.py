# Editor Python (probe). ARGS: {"body": "Accused", "clips": ["Stance", ...]}
# For each clip (sampled at 60 Hz, component space; the body faces +Y, so its right is -X and its left is +X):
#   length; loop seam: the largest distance (cm) any of ten bones moves between the first and the last frame, with
#   the root's travel taken out (under about 2 cm loops cleanly); travel of the root and of the pelvis;
#   for blows: t_raised (the sword hand's highest point before its fastest move) and t_land (its fastest moment);
#   pelvis: the time of its fastest move (the block hit's impact) and its largest sideways offset with direction and
#   the time it first reaches 80 % of that (the dodge's clear moment).
import unreal

BONES = ["pelvis", "spine_03", "head", "hand_l", "hand_r", "lowerarm_l", "lowerarm_r", "foot_l", "foot_r", "calf_r"]
W = unreal.AnimPoseSpaces.WORLD
out = {}
for clip in ARGS["clips"]:
    anim = unreal.EditorAssetLibrary.load_asset("/Game/Anim/%s/A_%s" % (ARGS["body"], clip))
    if not anim:
        out[clip] = "missing"
        continue
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    n = max(int(length * 60), 2)
    frames = []
    for i in range(n + 1):
        t = length * i / n
        p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
        g = {b: unreal.AnimPoseExtensions.get_bone_pose(p, b, W).translation for b in BONES + ["root"]}
        frames.append((t, g))
    r0, r1 = frames[0][1]["root"], frames[-1][1]["root"]

    def rel(f, b):
        v, r = f[1][b], f[1]["root"]
        return (v.x - r.x, v.y - r.y, v.z)

    seam = max(sum((a - c) ** 2 for a, c in zip(rel(frames[0], b), rel(frames[-1], b))) ** 0.5 for b in BONES)
    hand = [(f[0], f[1]["hand_r"]) for f in frames]
    sp = [(hand[i][0], ((hand[i][1].x - hand[i - 1][1].x) ** 2 + (hand[i][1].y - hand[i - 1][1].y) ** 2 + (hand[i][1].z - hand[i - 1][1].z) ** 2) ** 0.5 / 100.0 / (hand[i][0] - hand[i - 1][0])) for i in range(1, len(hand))]
    k = max(range(len(sp)), key=lambda i: sp[i][1])
    t_land, peak = sp[k]
    t_raised = max(((t, v.z) for t, v in hand if t <= t_land), key=lambda x: x[1])[0]
    pel = [(f[0], f[1]["pelvis"]) for f in frames]
    p0 = pel[0][1]
    psp = [(pel[i][0], ((pel[i][1].x - pel[i - 1][1].x) ** 2 + (pel[i][1].y - pel[i - 1][1].y) ** 2) ** 0.5 / (pel[i][0] - pel[i - 1][0])) for i in range(1, len(pel))]
    j = max(range(len(psp)), key=lambda i: psp[i][1])
    side = max(pel, key=lambda x: abs(x[1].x - p0.x))
    off = side[1].x - p0.x
    clear = next((t for t, v in pel if abs(v.x - p0.x) >= 0.8 * abs(off)), None)
    out[clip] = {"length_s": round(length, 3), "loop_seam_cm": round(seam, 1),
                 "root_travel_cm": [round(r1.x - r0.x, 1), round(r1.y - r0.y, 1)],
                 "pelvis_travel_cm": [round(pel[-1][1].x - p0.x, 1), round(pel[-1][1].y - p0.y, 1)],
                 "hand_r": {"t_raised": round(t_raised, 2), "t_land": round(t_land, 2), "peak_m_s": round(peak, 1)},
                 "pelvis_fastest_s": round(psp[j][0], 2), "pelvis_fastest_cm_s": round(psp[j][1], 0),
                 "pelvis_side_max_cm": round(off, 1), "side": "left (+X)" if off > 0 else "right (-X)",
                 "side_clear_80pct_s": round(clear, 2) if clear is not None else None}
out
