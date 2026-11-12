# Editor Python (probe). ARGS: {"anim": "...A_Pistol_Rest", "loc": [..], "rot": [..], "samples": 9}
# Per sample: the barrel's direction (grip +Z), the slide's up (grip +X . world Z), and how far the pistol's points
# (butt, grip centre, trigger guard, muzzle; grip space cm) are from the right thigh's bone line (thigh_r -> calf_r),
# so a value under the thigh's own radius (about 9 cm on these bodies) means the gun is in the leg.
import unreal

anim = unreal.load_asset(ARGS["anim"])
length = unreal.AnimationLibrary.get_sequence_length(anim)
n = ARGS.get("samples", 9)
W = unreal.AnimPoseSpaces.WORLD
g = unreal.Transform(location=unreal.Vector(*ARGS["loc"]), rotation=unreal.Quat(*ARGS["rot"]).rotator())
PTS = {"butt": (-8.5, 0, -1), "grip": (0, 0, 0), "guard": (-2, 0, 6), "muzzle": (4.9, 0, 16.5), "slide_back": (5, 0, -4)}


def seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, ((p - a).dot(ab)) / max(ab.dot(ab), 1e-6)))
    return (p - (a + ab * t)).length()


rows = []
for i in range(n):
    t = length * i / max(n - 1, 1)
    pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
    hand = unreal.AnimPoseExtensions.get_bone_pose(pose, "hand_r", W)
    th = unreal.AnimPoseExtensions.get_bone_pose(pose, "thigh_r", W).translation
    ca = unreal.AnimPoseExtensions.get_bone_pose(pose, "calf_r", W).translation
    grip = g * hand
    q = grip.rotation
    b = q.rotate_vector(unreal.Vector(0, 0, 1))
    u = q.rotate_vector(unreal.Vector(1, 0, 0))
    d = {k: round(seg_dist(grip.transform_location(unreal.Vector(*v)), th, ca), 1) for k, v in PTS.items()}
    m = grip.transform_location(unreal.Vector(*PTS["muzzle"]))
    rows.append({"t": round(t, 2), "barrel": [round(b.x, 2), round(b.y, 2), round(b.z, 2)], "slide_up_z": round(u.z, 2),
                 "from_thigh_line_cm": d, "muzzle_z": round(m.z, 1)})
{"length": round(length, 3), "rows": rows}
