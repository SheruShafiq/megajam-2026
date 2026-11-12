# Editor Python, run in a project that received the clips as copied .uasset files.
# For every clip: does it load, which skeleton does it point at, does that match the body's own skeleton,
# and does it evaluate (pelvis and head heights at the middle of the clip).
import unreal

out = []
for body in ["Accused", "Wife", "Brother", "Faceless"]:
    want = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s_Skeleton" % (body, body.lower(), body)
    for d in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/Anim/" + body, recursive=False):
        anim = unreal.EditorAssetLibrary.load_asset(str(d.package_name))
        row = {"clip": str(d.package_name), "loaded": anim is not None}
        if anim:
            skel = anim.get_editor_property("skeleton")
            row["skeleton_ok"] = bool(skel) and skel.get_path_name().split(".")[0] == want
            length = unreal.AnimationLibrary.get_sequence_length(anim)
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length / 2, unreal.AnimPoseEvaluationOptions())
            row["mid_pelvis_z"] = round(unreal.AnimPoseExtensions.get_bone_pose(pose, "pelvis", unreal.AnimPoseSpaces.WORLD).translation.z, 1)
            row["mid_head_z"] = round(unreal.AnimPoseExtensions.get_bone_pose(pose, "head", unreal.AnimPoseSpaces.WORLD).translation.z, 1)
        out.append(row)
bad = [r for r in out if not r["loaded"] or not r.get("skeleton_ok")]
{"clips": len(out), "bad": bad, "sample": out[:2]}
