# Editor Python (probe). ARGS: {"file": "D:/.../PistolClyde.glb", "folder": "/Game/Held/PistolClyde"}
# Import a held model (GLB, already in the frame its grips were fitted to: match_held.py) as a static mesh, replacing an
# earlier import, and save. Returns the static mesh paths. Written during the jam (2026-11-13).
import unreal

t = unreal.AssetImportTask()
t.filename = ARGS["file"]
t.destination_path = ARGS["folder"]
t.automated = True
t.replace_existing = True
t.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out = [str(d.package_name) for d in reg.get_assets_by_path(ARGS["folder"], recursive=True)
       if str(d.asset_class_path.asset_name) == "StaticMesh"]
unreal.EditorAssetLibrary.save_directory(ARGS["folder"], only_if_is_dirty=False, recursive=True)
out
