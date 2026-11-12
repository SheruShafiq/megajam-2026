# Saves every unsaved map and asset in the open editor (run before a restart or a commit).
import unreal

unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
