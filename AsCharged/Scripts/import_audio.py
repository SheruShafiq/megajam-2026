# Imports every WAV in AsCharged/SourceAudio as a SoundWave in /Game/Audio and saves it.
#   python tools/uemcp.py py AsCharged/Scripts/import_audio.py
# Safe to run again: existing sounds are replaced by the file on disk.
import os

import unreal

SOURCE = os.path.join(unreal.Paths.project_dir(), "SourceAudio")
tasks = []
for name in sorted(os.listdir(SOURCE)):
    if not name.lower().endswith(".wav"):
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SOURCE, name))
    task.set_editor_property("destination_path", "/Game/Audio")
    task.set_editor_property("destination_name", "S_" + os.path.splitext(name)[0])
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    name = task.get_editor_property("destination_name")
    if name.startswith(("S_amb_", "S_music_")):
        wave = unreal.EditorAssetLibrary.load_asset("/Game/Audio/" + name)
        if wave and not wave.get_editor_property("looping"):
            wave.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_asset("/Game/Audio/" + name)
sorted(str(path) for task in tasks for path in task.get_editor_property("imported_object_paths"))
