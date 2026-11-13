# Editor Python (game editor, the driver). ARGS: {"glb": path, "name": "vee_cut", "clip": "Atk_Cut_K"}
# Imports a Kimodo GLB (bvh_to_glb.py) under /Game/Anim/Wife/Src/<name> and retargets its motion onto Vee (SK_VeeV3,
# the wife's skeleton) as /Game/Anim/Wife/A_<clip>. Written during the jam (2026-11-13, claude-anim).
import unreal
eal = unreal.EditorAssetLibrary
name = ARGS["name"]
dest = "/Game/Anim/Wife/Src/" + name
rep = {}
if eal.does_directory_exist(dest):
    eal.delete_directory(dest)
t = unreal.AssetImportTask()
t.set_editor_property("filename", ARGS["glb"])
t.set_editor_property("destination_path", dest)
t.set_editor_property("automated", True)
t.set_editor_property("replace_existing", True)
t.set_editor_property("save", True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
assets = eal.list_assets(dest, recursive=True)
rep["imported"] = assets
anim = [a for a in assets if eal.find_asset_data(a).asset_class_path.asset_name == "AnimSequence"]
mesh = [a for a in assets if eal.find_asset_data(a).asset_class_path.asset_name == "SkeletalMesh"]
rep["anim"], rep["mesh"] = anim, mesh
rep
