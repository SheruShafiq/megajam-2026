# Imports every PNG in AsCharged/SourceArt/ui as a texture in /Game/Look/UI (interface pictures: stamps).
# Run in the editor:  python tools/uemcp.py py AsCharged/Scripts/import_ui_art.py
import os

import unreal

SOURCE = os.path.join(unreal.Paths.project_dir(), "SourceArt", "ui")
tools = unreal.AssetToolsHelpers.get_asset_tools()
made = []
for name in sorted(os.listdir(SOURCE)):
    if not name.lower().endswith(".png"):
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SOURCE, name))
    task.set_editor_property("destination_path", "/Game/Look/UI")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    path = "/Game/Look/UI/" + os.path.splitext(name)[0]
    texture = unreal.load_asset(path)
    if texture:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)   # UI: no block compression
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property("never_stream", True)
        unreal.EditorAssetLibrary.save_asset(path)
        made.append(path)
str(made)
