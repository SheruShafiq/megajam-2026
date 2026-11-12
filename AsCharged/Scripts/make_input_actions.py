# Creates the Enhanced Input action assets the C++ controller loads by path.
# The key mappings themselves are built in C++ (ACPlayerController), so they stay readable in git.
import unreal

ACTIONS = {
    "IA_Move": unreal.InputActionValueType.AXIS2D,
    "IA_Look": unreal.InputActionValueType.AXIS2D,
    "IA_LookStick": unreal.InputActionValueType.AXIS2D,
    "IA_Aim": unreal.InputActionValueType.BOOLEAN,
    "IA_Sprint": unreal.InputActionValueType.BOOLEAN,
    "IA_Fire": unreal.InputActionValueType.BOOLEAN,
    "IA_Parry": unreal.InputActionValueType.BOOLEAN,
}
tools = unreal.AssetToolsHelpers.get_asset_tools()
made = []
for name, value_type in ACTIONS.items():
    path = "/Game/Input/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        continue
    action = tools.create_asset(name, "/Game/Input", unreal.InputAction, None)
    action.set_editor_property("value_type", value_type)
    unreal.EditorAssetLibrary.save_asset(path)
    made.append(name)
made
