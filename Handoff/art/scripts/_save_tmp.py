
import unreal
for f in ARGS["folders"]:
    unreal.EditorAssetLibrary.save_directory(f, only_if_is_dirty=False, recursive=True)
"saved"
