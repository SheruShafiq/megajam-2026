# Editor Python (probe). ARGS: {"mesh": "/Game/Characters/.../SK_X", "bones": ["index_01_r", ...]}
# The named bones' own parent-relative translations in the mesh's reference pose (cm): what a rotation-only curl
# must keep, so a curl made on another body does not give this body that body's finger lengths.
import unreal

mesh = unreal.load_asset(ARGS["mesh"])
skel = mesh.get_editor_property("skeleton")
ref = unreal.AnimPoseExtensions.get_reference_pose(skel)
out = {}
for b in ARGS["bones"]:
    t = unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.LOCAL).translation
    out[b] = [t.x, t.y, t.z]
out
