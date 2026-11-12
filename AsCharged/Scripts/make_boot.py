# Makes the game's first map, L_Boot: an empty level whose game mode shows the cards while the film's map
# (L_Main) loads behind them. Run in the editor:  python tools/uemcp.py py AsCharged/Scripts/make_boot.py
# It leaves the editor on L_Main again. Written during the jam (2026-11-12).
import unreal

BOOT = "/Game/Maps/L_Boot"
MAIN = "/Game/Maps/L_Main"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
made = unreal.EditorAssetLibrary.does_asset_exist(BOOT)
if not made:
    levels.new_level(BOOT)
else:
    levels.load_level(BOOT)
# Its game mode comes from the project's settings (GameModeMapPrefixes in DefaultEngine.ini), by the map's name.
saved = levels.save_current_level()
levels.load_level(MAIN)
str({"existed": made, "saved": saved})
