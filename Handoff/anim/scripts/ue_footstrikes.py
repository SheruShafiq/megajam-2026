# Editor Python. ARGS: {"anims": [...]}
# When each foot strikes, as a fraction of the clip. A foot swings forward relative to the hips, then lands
# and carries the body back: the strike is where its velocity along the direction of travel, measured
# relative to the pelvis, turns from forward to backward (sampled at 120 Hz, a little smoothed).
# Direction of travel: the root's own travel over the clip (root-motion clips), else the body's forward (+Y).
import unreal

out = {}
for path in ARGS["anims"]:
    anim = unreal.EditorAssetLibrary.load_asset(path)
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    n = max(int(length * 120), 8)
    rel = {"foot_l": [], "foot_r": []}
    roots = []
    for i in range(n + 1):
        p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length * i / n, unreal.AnimPoseEvaluationOptions())
        g = lambda b: unreal.AnimPoseExtensions.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD).translation
        pel = g("pelvis")
        roots.append(g("root"))
        for b in rel:
            f = g(b)
            rel[b].append((f.x - pel.x, f.y - pel.y))
    dx, dy = roots[-1].x - roots[0].x, roots[-1].y - roots[0].y
    norm = (dx * dx + dy * dy) ** 0.5
    d = (dx / norm, dy / norm) if norm > 10 else (0.0, 1.0)
    row = {}
    for b, track in rel.items():
        along = [x * d[0] + y * d[1] for x, y in track]
        k = 4
        vel = [(along[min(i + k, n)] - along[max(i - k, 0)]) for i in range(n + 1)]
        strikes = [round(i / n, 3) for i in range(1, n + 1) if vel[i - 1] > 0 >= vel[i]]
        row[b] = strikes
    out[path.rsplit("/", 1)[1]] = {"length": round(length, 3), "travel": [round(d[0], 2), round(d[1], 2)],
                                    "left": row["foot_l"], "right": row["foot_r"]}
out
