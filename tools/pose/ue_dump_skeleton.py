# Runs inside the Unreal editor (tools/uemcp.py py). Tool script prepared before the jam; no game content.
# ARGS: {"component": "<path of a SkeletalMeshComponent in the level>"}
# Returns the mesh's own reference skeleton: bones in index order, each with its parent and its
# parent-relative (local) reference transform. Positions in cm, rotations as quaternions (x, y, z, w).
component = unreal.load_object(None, ARGS["component"])
bones = []
for index in range(component.get_num_bones()):
    name = component.get_bone_name(index)
    transform = component.get_ref_pose_transform(index)
    loc, rot, scale = transform.translation, transform.rotation, transform.scale3d
    bones.append({
        "name": str(name),
        "parent": str(component.get_parent_bone(name)),
        "pos": [loc.x, loc.y, loc.z],
        "rot": [rot.x, rot.y, rot.z, rot.w],
        "scale": [scale.x, scale.y, scale.z],
    })
{"mesh": component.get_skinned_asset().get_path_name(), "bones": bones}
