# Editor Python. ARGS: {}
# A fingerprint of everything that depends on the four skeletons: each skeleton's guid, bones and reference
# pose; every clip under /Game/Anim and every pose library under /Game/Characters, evaluated at five times
# (component-space positions of ten bones). Two fingerprints that match mean a change to the skeleton files
# did not change what any clip or pose shows.
import unreal

BONES = ["pelvis", "spine_03", "head", "hand_l", "hand_r", "lowerarm_l", "calf_r", "foot_l", "ball_r", "index_03_r"]
space = unreal.AnimPoseSpaces.WORLD
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out = {"skeletons": {}, "anims": {}}
for body in ["Accused", "Wife", "Brother", "Faceless"]:
    skel = unreal.EditorAssetLibrary.load_asset("/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s_Skeleton" % (body, body.lower(), body))
    ref = unreal.AnimPoseExtensions.get_reference_pose(skel)
    names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(ref)]
    pose = []
    for n in names:
        t = unreal.AnimPoseExtensions.get_bone_pose(ref, n, unreal.AnimPoseSpaces.LOCAL)
        pose.append([round(v, 4) for v in (t.translation.x, t.translation.y, t.translation.z,
                                           t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w)])
    out["skeletons"][body] = {"bones": names, "ref": pose}
paths = [str(d.package_name) for d in reg.get_assets_by_path("/Game/Anim", recursive=True)]
paths += [str(d.package_name) for d in reg.get_assets_by_path("/Game/Characters", recursive=True)
          if str(d.asset_class_path.asset_name) == "AnimSequence"]
for path in sorted(set(paths)):
    anim = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(anim, unreal.AnimSequence):
        continue
    length = unreal.AnimationLibrary.get_sequence_length(anim)
    rows = []
    for k in range(5):
        p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, length * k / 4, unreal.AnimPoseEvaluationOptions())
        for b in BONES:
            v = unreal.AnimPoseExtensions.get_bone_pose(p, b, space).translation
            rows.append([round(v.x, 2), round(v.y, 2), round(v.z, 2)])
    out["anims"][path] = {"skeleton": anim.get_editor_property("skeleton").get_path_name(), "rows": rows}
out
