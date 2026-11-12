# Editor Python (probe). ARGS: {"anim": "/Game/Anim/Accused/A_Look_Idle_Pistol", "side": "r"}
# Where the curled fingers actually close, in the hand bone's own space (cm): per finger the knuckle (_01), the
# middle joint (_02) and the last joint (_03), and the fist's centre line (fit through the middle of each finger's
# curl). A held handle belongs on that line; grips.json's location is compared against it.
import unreal

anim = unreal.load_asset(ARGS["anim"])
side = ARGS.get("side", "r")
p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, unreal.AnimPoseEvaluationOptions())
W = unreal.AnimPoseSpaces.WORLD
hand = unreal.AnimPoseExtensions.get_bone_pose(p, "hand_" + side, W)
inv = hand.inverse()
out = {}
centres = []
for f in ("index", "middle", "ring", "pinky"):
    pts = []
    for k in ("01", "02", "03"):
        v = unreal.AnimPoseExtensions.get_bone_pose(p, "%s_%s_%s" % (f, k, side), W).translation
        l = inv.transform_location(v)
        pts.append([round(l.x, 1), round(l.y, 1), round(l.z, 1)])
    out[f] = pts
    # the curl's middle: halfway between the knuckle and the last joint, nudged toward the middle joint
    c = [(pts[0][i] + pts[2][i]) * 0.35 + pts[1][i] * 0.3 for i in range(3)]
    centres.append(c)
    out[f + "_centre"] = [round(x, 1) for x in c]
for k in ("01", "02", "03"):
    v = unreal.AnimPoseExtensions.get_bone_pose(p, "thumb_%s_%s" % (k, side), W).translation
    l = inv.transform_location(v)
    out["thumb_" + k] = [round(l.x, 1), round(l.y, 1), round(l.z, 1)]
mean = [sum(c[i] for c in centres) / len(centres) for i in range(3)]
axis = [centres[0][i] - centres[-1][i] for i in range(3)]
n = sum(a * a for a in axis) ** 0.5
out["fist_centre"] = [round(x, 2) for x in mean]
out["fist_axis_index_to_pinky_reversed"] = [round(a / n, 3) for a in axis]
out
