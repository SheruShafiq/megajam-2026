# Editor Python (probe, after the quiet window). ARGS: {"body": "accused", "mesh": "/Game/...SK_Accused.SK_Accused",
#   "poses": {"Sword_R": {"index_01_r": {"rot": [...], "pos": [...]}, ...}, ...}}
# Writes each finger pose as a one-frame AnimSequence (two equal keys) /Game/Anim/<Body>/A_Grip_<Object>_<R|L>
# holding the finger and thumb bones only, for the game to layer over the finger bones.
import unreal

mesh = unreal.load_asset(ARGS["mesh"])
skeleton = mesh.get_editor_property("skeleton")
folder = ARGS.get("folder") or "/Game/Anim/" + ARGS["body"].capitalize()
made = []
for key, bones in ARGS["poses"].items():
    name = "A_Grip_" + key
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    factory = unreal.AnimSequenceFactory()
    factory.set_editor_property("target_skeleton", skeleton)
    factory.set_editor_property("preview_skeletal_mesh", mesh)
    anim = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.AnimSequence, factory)
    ctrl = anim.get_editor_property("controller")
    ctrl.open_bracket(unreal.Text("grip"), False)
    ctrl.set_frame_rate(unreal.FrameRate(30, 1), False)
    ctrl.set_number_of_frames(unreal.FrameNumber(1), False)
    ctrl.remove_all_bone_tracks(False)
    one = unreal.Vector(1, 1, 1)
    for bone, k in bones.items():
        ctrl.add_bone_curve(bone, False)
        p, q = unreal.Vector(*k["pos"]), unreal.Quat(*k["rot"])
        ctrl.set_bone_track_keys(bone, [p, p], [q, q], [one, one], False)
    ctrl.close_bracket(False)
    unreal.EditorAssetLibrary.save_loaded_asset(anim)
    made.append(path)
made
