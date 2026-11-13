# Caps the cooked size of every texture by folder (the source stays as imported): characters 2048, held props 2048 (close-ups),
# set props 1024. Run in the editor:  python tools/uemcp.py py AsCharged/Scripts/cap_textures.py
# Written during the jam (2026-11-13), for the size pass (NOW.md step Z): the zip was 885 MB of 1 GB.
import unreal

CAPS = [("/Game/Props/Held", 2048), ("/Game/Characters", 2048), ("/Game/Props", 1024)]
reg = unreal.AssetRegistryHelpers.get_asset_registry()
done, seen = [], set()
for folder, cap in CAPS:
    for data in reg.get_assets_by_path(folder, recursive=True):
        if str(data.asset_class_path.asset_name) != "Texture2D":
            continue
        path = str(data.package_name)
        if path in seen:
            continue
        seen.add(path)
        tex = unreal.load_asset(path)
        size = max(tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
        now = tex.get_editor_property("max_texture_size")
        if size > cap and (now == 0 or now > cap):
            tex.set_editor_property("max_texture_size", cap)
            unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
            done.append([path, size, cap])
[len(seen), len(done), done[:8]]
