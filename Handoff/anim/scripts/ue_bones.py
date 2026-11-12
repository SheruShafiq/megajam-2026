# Editor Python. ARGS: {"mesh": "/Game/.../SK_X", "anim": "/Game/.../A_X" (optional)}
# The mesh's bounds, its first bones with their reference positions (component space), and the same bones
# at the start of the clip: enough to see a unit or root-scale mismatch.
import unreal

mesh = unreal.EditorAssetLibrary.load_asset(ARGS["mesh"])
skel = mesh.get_editor_property("skeleton")
ref = unreal.AnimPoseExtensions.get_reference_pose(skel)
names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(ref)]
W = unreal.AnimPoseSpaces.WORLD
L = unreal.AnimPoseSpaces.LOCAL
rows = []
for n in names[:6]:
    t = unreal.AnimPoseExtensions.get_bone_pose(ref, n, W)
    loc = unreal.AnimPoseExtensions.get_bone_pose(ref, n, L)
    rows.append([n, [round(t.translation.x, 1), round(t.translation.y, 1), round(t.translation.z, 1)],
                 "scale", [round(loc.scale3d.x, 3), round(loc.scale3d.y, 3), round(loc.scale3d.z, 3)]])
out = {"bounds": str(mesh.get_bounds().box_extent), "bones": len(names), "ref": rows}
if ARGS.get("anim"):
    anim = unreal.EditorAssetLibrary.load_asset(ARGS["anim"])
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, unreal.AnimPoseEvaluationOptions())
    out["anim_t0"] = [[n, [round(v, 1) for v in (lambda t: (t.translation.x, t.translation.y, t.translation.z))(unreal.AnimPoseExtensions.get_bone_pose(p, n, W))],
                       [round(v, 3) for v in (lambda t: (t.scale3d.x, t.scale3d.y, t.scale3d.z))(unreal.AnimPoseExtensions.get_bone_pose(p, n, L))]]
                      for n in names[:4]]
out
