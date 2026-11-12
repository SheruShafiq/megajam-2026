# Opens the game's map in the editor if it is not the open one (play mode runs whatever is open).
import unreal

MAP = "/Game/Maps/L_Main"
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if not world or world.get_path_name().split(".")[0] != MAP:
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP)
unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name()
