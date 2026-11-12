# Saves the project's content folder by folder (run before a restart or a commit).
# Not the editor's "save everything" call: that one froze the editor on 2026-11-12.
import unreal

saved = []
for folder in ("/Game/Characters", "/Game/Props", "/Game/Audio", "/Game/Look", "/Game/Input", "/Game/FX"):
    if unreal.EditorAssetLibrary.does_directory_exist(folder):
        saved.append([folder, unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=True, recursive=True)])
saved
