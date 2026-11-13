# Editor Python (the probe). ARGS: {"clip": "/Game/Anim/VeeV3/A_Vid_Slash1", "poses": {bone: {"rot": [x,y,z,w], "pos": [x,y,z]}}}
# Holds the given finger and thumb bones at fixed poses for the whole clip, so a film in the probe shows the hands the
# way the game's finger layer shows them (a curl per hand, never the clip's own fingers: a body solved from video has
# none). For films only: in the game the layer does this at run time. claude-vidmo, 2026-11-13.
import unreal

anim = unreal.load_asset(ARGS["clip"])
ctrl = anim.get_editor_property("controller")
n = unreal.AnimationLibrary.get_num_frames(anim) + 1
one = unreal.Vector(1, 1, 1)
ctrl.open_bracket(unreal.Text("fingers"), False)
done = []
for bone, k in ARGS["poses"].items():
    ctrl.add_bone_curve(bone, False)        # a bone that already has a track keeps it; the keys below replace it
    p, q = unreal.Vector(*k["pos"]), unreal.Quat(*k["rot"])
    ctrl.set_bone_track_keys(bone, [p] * n, [q] * n, [one] * n, False)
    done.append(bone)
ctrl.close_bracket(False)
unreal.EditorAssetLibrary.save_loaded_asset(anim)
{"clip": ARGS["clip"], "keys": n, "bones": len(done)}
