# Editor Python. ARGS: {"folders": ["/Game/Anim/Accused", ...]}
# For every clip: the root bone's height (component space) at the start, middle and end. A root that should stand
# on the floor reads 0; a root generated at the pelvis reads about 90.
import unreal

reg = unreal.AssetRegistryHelpers.get_asset_registry()
out = {}
for folder in ARGS["folders"]:
    for d in reg.get_assets_by_path(folder, recursive=False):
        anim = unreal.EditorAssetLibrary.load_asset(str(d.package_name))
        if not isinstance(anim, unreal.AnimSequence):
            continue
        length = unreal.AnimationLibrary.get_sequence_length(anim)
        zs = []
        for t in (0.0, length / 2, length):
            p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, t, unreal.AnimPoseEvaluationOptions())
            zs.append(round(unreal.AnimPoseExtensions.get_bone_pose(p, "root", unreal.AnimPoseSpaces.WORLD).translation.z, 1))
        out[str(d.package_name).replace("/Game/Anim/", "")] = zs
out
