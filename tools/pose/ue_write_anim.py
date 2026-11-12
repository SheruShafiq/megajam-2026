# Runs inside the Unreal editor (tools/uemcp.py py). Tool script prepared before the jam; no game content.
# Writes solved poses into an AnimSequence, one key per pose, creating the asset if needed.
# ARGS: {"mesh": "<SkeletalMesh path>", "folder": "/Game/...", "name": "A_Name", "fps": 30,
#        "bones": {"<bone>": {"pos": [[x, y, z], ...], "rot": [[x, y, z, w], ...]}}, "save": false}
# Every bone carries the same number of keys (at least two). Returns the asset path and what was written.
mesh = unreal.load_asset(ARGS["mesh"]) or unreal.EditorAssetLibrary.load_asset(ARGS["mesh"])
if mesh is None:
    raise RuntimeError("no SkeletalMesh at " + ARGS["mesh"])
skeleton = mesh.get_editor_property("skeleton")
path = ARGS["folder"] + "/" + ARGS["name"]
# Ask for the asset itself: the asset registry can say "not there" for a moment after a re-import in the same folder.
anim = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else unreal.find_asset(path)
if anim is None:
    anim = unreal.load_asset(path)
created = anim is None
if created:
    factory = unreal.AnimSequenceFactory()
    factory.set_editor_property("target_skeleton", skeleton)
    factory.set_editor_property("preview_skeletal_mesh", mesh)
    anim = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ARGS["name"], ARGS["folder"], unreal.AnimSequence, factory)

key_count = len(next(iter(ARGS["bones"].values()))["rot"])
controller = anim.get_editor_property("controller")
controller.open_bracket(unreal.Text("posekit"), False)
controller.set_frame_rate(unreal.FrameRate(int(ARGS.get("fps", 30)), 1), False)
controller.set_number_of_frames(unreal.FrameNumber(max(key_count - 1, 1)), False)
controller.remove_all_bone_tracks(False)
written, refused = 0, []
one = unreal.Vector(1.0, 1.0, 1.0)
for bone, keys in ARGS["bones"].items():
    if not controller.add_bone_curve(bone, False):
        refused.append(bone)
        continue
    positions = [unreal.Vector(p[0], p[1], p[2]) for p in keys["pos"]]
    rotations = [unreal.Quat(q[0], q[1], q[2], q[3]) for q in keys["rot"]]
    if controller.set_bone_track_keys(bone, positions, rotations, [one] * len(positions), False):
        written += 1
    else:
        refused.append(bone)
controller.close_bracket(False)
if ARGS.get("save"):
    unreal.EditorAssetLibrary.save_loaded_asset(anim)
{"asset": anim.get_path_name(), "created": created, "keys": key_count, "bones_written": written, "refused": refused}
