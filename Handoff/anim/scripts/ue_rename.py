# Editor Python. ARGS: {"pairs": [["/Game/Anim/Wife/A_Lib_SwordSlash", "/Game/Anim/Wife/A_Atk_Cut"], ...]}
# Duplicates each clip under its game name (the original stays, so nothing points at a redirector), saves it.
import unreal

eal = unreal.EditorAssetLibrary
done = []
for src, dst in ARGS["pairs"]:
    if eal.does_asset_exist(dst):
        eal.delete_asset(dst)
    copy = eal.duplicate_asset(src, dst)
    eal.save_loaded_asset(copy)
    done.append(dst)
done
