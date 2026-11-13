# Editor Python. ARGS: {"clips": ["/Game/Anim/Judge/A_Preside", ...], "pelvis_from": "rest"}
# A retargeted clip whose root (or hips) travel came out wrong (the judge's text-to-motion clips from Meshy's FBX had the
# root 86 m up and he left the picture): the root is put at its rest (at the origin; it rests turned on these skeletons), and the hips' position at the
# skeleton's rest, on every frame; every rotation is kept. Written during the jam (2026-11-13).
import unreal

out = {}
L = unreal.AnimPoseSpaces.LOCAL
for path in ARGS["clips"]:
    a = unreal.load_asset(path)
    skel = a.get_editor_property("skeleton")
    ref = unreal.AnimPoseExtensions.get_reference_pose(skel)
    rest_pelvis = unreal.AnimPoseExtensions.get_bone_pose(ref, "pelvis", L).translation
    rest_root = unreal.AnimPoseExtensions.get_bone_pose(ref, "root", L)   # the root rests turned on these skeletons
    n = a.get_editor_property("number_of_sampled_keys") if hasattr(a, "number_of_sampled_keys") else None
    n = unreal.AnimationLibrary.get_num_frames(a) + 1 if hasattr(unreal.AnimationLibrary, "get_num_frames") else n
    length = a.get_play_length()
    # the hips keep the turn they have in the body's own space (the bad root was turned too: keeping the hips' local turn
    # under a corrected root laid the judge on his side)
    rots = []
    q0 = rest_root.rotation
    root_inv = q0.inversed() if hasattr(q0, "inversed") else unreal.MathLibrary.quat_inversed(q0)
    for i in range(n):
        t = min(length, length * i / max(1, n - 1))
        p = unreal.AnimPoseExtensions.get_anim_pose_at_time(a, t, unreal.AnimPoseEvaluationOptions())
        world = unreal.AnimPoseExtensions.get_bone_pose(p, "pelvis", unreal.AnimPoseSpaces.WORLD).rotation
        rots.append(unreal.MathLibrary.multiply_quat_quat(root_inv, world) if hasattr(unreal.MathLibrary, "multiply_quat_quat") else root_inv * world)
    ctrl = a.controller
    ctrl.set_bone_track_keys("root", [rest_root.translation] * n, [rest_root.rotation] * n, [unreal.Vector(1, 1, 1)] * n, True)
    ctrl.set_bone_track_keys("pelvis", [rest_pelvis] * n, rots, [unreal.Vector(1, 1, 1)] * n, True)
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(a, length * 0.5, unreal.AnimPoseEvaluationOptions())
    W = unreal.AnimPoseSpaces.WORLD
    out[path] = {"keys": n, "pelvis_world": str(unreal.AnimPoseExtensions.get_bone_pose(p, "pelvis", W).translation),
                 "hand_r_world": str(unreal.AnimPoseExtensions.get_bone_pose(p, "hand_r", W).translation)}
out
