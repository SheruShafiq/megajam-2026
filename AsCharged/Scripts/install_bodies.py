"""Install the new character bodies beside the old ones in the open game editor, each sharing its old body's skeleton
asset so every clip, pose library and curl made for that body binds to it unchanged.

  python AsCharged/Scripts/install_bodies.py [--only accused,wife,brother]

Each new mesh lands in /Game/Characters/<Body>/<file name>/SkeletalMeshes/SK_<New> (the GLB's file name is the folder);
(an import may not change a mesh's skeleton afterwards, so it is given to the import). The old mesh stays where it was: ACFighter::SetBody tries the new path first
and falls back to the old (ac.OldBodies 1 forces the old). The game plays each body's clips with that body's own bone
lengths (ACAnim.cpp OwnProportions), because the clips were made on the old bodies. Bodies are the human's Meshy models,
rigged in Handoff/anim (see Handoff/anim/INSTALL_NEW_BODIES.md). Written during the jam (2026-11-13).
"""
import argparse
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

# old body -> (new GLB, new asset name). The GLB file names make the folders the code looks in.
NEW = {
    "accused": ("Handoff/anim/bodies/game/clydev2_ue.glb", "Accused", "SK_ClydeV2"),
    "wife": ("Handoff/anim/bodies/game/veev3_ue.glb", "Wife", "SK_VeeV3"),
    "brother": ("Handoff/anim/bodies/game/brotherv2_ue.glb", "Brother", "SK_BrotherV2"),
    # bodies with no first-day body of their own: beside their donor, in its skeleton (ACFighter::SetBody Donors)
    "judge": ("Handoff/anim/bodies/game/judgev2_ue.glb", "Faceless", "SK_JudgeV2"),
    "elderman": ("Handoff/anim/bodies/game/elderman_ue.glb", "Faceless", "SK_ElderMan"),
    "elderwoman": ("Handoff/anim/bodies/game/elderwoman_ue.glb", "Wife", "SK_ElderWoman"),
    # the human's second cast (Nov 13 evening, approved "Yes, all three"): bones framed as the v2 bodies', so their clips serve
    "clydev3": ("Handoff/characters_in/meshy_20261113/fitted/clydev3_ue.glb", "Accused", "SK_ClydeV3"),
    "judgev3": ("Handoff/characters_in/meshy_20261113/fitted/judgev3_ue.glb", "Faceless", "SK_JudgeV3"),
    "axonv3": ("Handoff/characters_in/meshy_20261113/fitted/axonv3_ue.glb", "Brother", "SK_AxonV3"),
    # Nov 14, his note 4: the chest 30% less deep (scripts/cast_slim_torso.py); a new asset (a reimport kept the old geometry)
    "axonv3b": ("Handoff/characters_in/meshy_20261113/fitted/axonv3b_ue.glb", "Brother", "SK_AxonV3b"),
    # his background figures (claude-cast, Nov 14 night; fitted against the clip donors): the court's gallery
    "npc_ponytail": ("Handoff/characters_in/meshy_20261113/fitted/npc/npc_ponytail_ue.glb", "Wife", "SK_NpcPonytail"),
    "npc_suitm": ("Handoff/characters_in/meshy_20261113/fitted/npc/npc_suitm_ue.glb", "Faceless", "SK_NpcSuitM"),
    "npc_casual": ("Handoff/characters_in/meshy_20261113/fitted/npc/npc_casual_ue.glb", "Faceless", "SK_NpcCasual"),
    "npc_suitw": ("Handoff/characters_in/meshy_20261113/fitted/npc/npc_suitw_ue.glb", "Wife", "SK_NpcSuitW"),
    # claude-side, Nov 14 night: the shelf under the collar evened on top of the driver's slim (cast_chest_profile.py)
    "axonv3c": ("Handoff/characters_in/meshy_20261113/fitted/axonv3c_ue.glb", "Brother", "SK_AxonV3c"),
}
SHARE = r'''
import unreal
out = {}
for new_path, old_skel in ARGS["pairs"]:
    m = unreal.load_asset(new_path)
    unreal.EditorAssetLibrary.save_asset(new_path, only_if_is_dirty=False)
    # the skeleton an earlier import made for the mesh itself, now unused
    stray = new_path + "_Skeleton"
    gone = False
    if unreal.EditorAssetLibrary.does_asset_exist(stray) and not unreal.EditorAssetLibrary.find_package_referencers_for_asset(stray):
        gone = unreal.EditorAssetLibrary.delete_asset(stray)
    out[new_path] = [m.get_editor_property("skeleton").get_path_name(), "stray skeleton deleted" if gone else ""]
out
'''


def call(fn, *a, **k):
    for _ in range(90):
        try:
            return fn(*a, **k)
        except RuntimeError as e:
            if "slow task" in str(e) or "in flight" in str(e):
                time.sleep(10)
                continue
            raise


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="accused,wife,brother,judge,elderman,elderwoman")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    pairs = []
    for key in a.only.split(","):
        glb, body, asset = NEW[key]
        old_skel = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s_Skeleton" % (body, body.lower(), body)
        r = call(c.tool, "EditorToolset.SkeletalMeshToolset.ImportFile",
                 {"folderPath": "/Game/Characters/" + body, "assetName": asset, "sourceFile": os.path.join(REPO, glb).replace("\\", "/"),
                  "skeleton": {"refPath": old_skel + "." + old_skel.rsplit("/", 1)[1]},
                  "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
        mesh = [x["refPath"].split(".")[0] for x in r if x["refPath"].split(".")[0].endswith("/" + asset)][0]
        pairs.append([mesh, old_skel])
        print(key, "imported", mesh, flush=True)
    tmp = os.path.join(os.environ.get("TEMP", HERE), "install_bodies_%d.py" % os.getpid())
    open(tmp, "w", encoding="utf-8").write(SHARE)
    try:
        print(call(c.python, tmp, {"pairs": pairs}))
    finally:
        os.remove(tmp)


if __name__ == "__main__":
    main()
