# Editor Python. ARGS: {"fbx": path, "dest": "/Game/Anim/Wife/Src/<name>", "skeleton": optional existing skeleton path}
# Imports a Mixamo FBX straight (its GLB route scaled the hips' travel 100 times in the retargeter, Nov 13): with a
# mesh it makes its own skeleton; without one (the packs) it uses the given skeleton. Materials and textures are not
# imported. Written during the jam (2026-11-13, claude-anim).
import unreal
eal = unreal.EditorAssetLibrary
dest = ARGS["dest"]
if eal.does_directory_exist(dest):
    eal.delete_directory(dest)
ui = unreal.FbxImportUI()
ui.set_editor_property("import_mesh", True)
ui.set_editor_property("import_as_skeletal", True)
ui.set_editor_property("import_animations", True)
ui.set_editor_property("import_materials", False)
ui.set_editor_property("import_textures", False)
ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
if ARGS.get("skeleton"):
    ui.set_editor_property("skeleton", unreal.load_asset(ARGS["skeleton"]))
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
ui.anim_sequence_import_data.set_editor_property("import_bone_tracks", True)
t = unreal.AssetImportTask()
t.set_editor_property("filename", ARGS["fbx"])
t.set_editor_property("destination_path", dest)
t.set_editor_property("automated", True)
t.set_editor_property("replace_existing", True)
t.set_editor_property("save", True)
t.set_editor_property("options", ui)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
assets = eal.list_assets(dest, recursive=True)
{a: str(eal.find_asset_data(a).asset_class_path.asset_name) for a in assets}
