"""Get rigged bodies ready to film in the probe: import each GLB, give it the figure look (rim per slot, outline),
retarget the mannequin's idle, walk and pistol clips onto it, and compose the pistol-held versions (the curl of a donor
body, rotation only, so the body's own finger lengths stay). The root is locked in every clip (the film stands them
in place; the game moves bodies itself).

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/prep_bodies.py ClydeV2 VeeV3

Bodies are in BODIES below. Never run while a packaged game is running (the caller checks). Written during the jam
(2026-11-13); prep_film.py did the same for the first two bodies.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
from prep_film import SAVE, call, uemcp  # noqa: E402

PY = sys.executable
M = "/Game/Characters/Mannequins/Anims/"
CLIPS = {"Idle": M + "Unarmed/MM_Idle", "Walk_F": M + "Unarmed/Walk/MF_Unarmed_Walk_Fwd",
         "Pistol_Aim": M + "Pistol/MF_Pistol_Idle_ADS", "Pistol_Walk": M + "Pistol/Walk/MF_Pistol_Walk_Fwd",
         "Pistol_Fire": M + "Pistol/MM_Pistol_Fire"}
BODIES = {
    "ClydeV2": {"glb": "D:/t/gen/clyde_v2/clydev2_ue.glb", "src": "D:/t/gen/clyde_v2/clyde_v2_ue.glb",
                "skeleton": "D:/t/gen/clyde_v2/clydev2_skeleton.json", "curl_from": "accused", "hint": "humanoid"},
    "VeeV3": {"glb": "D:/t/gen/vee_v3/veev3_ue.glb", "src": "D:/t/gen/vee_v3/vee_v3_ue.glb",
              "skeleton": "D:/t/gen/vee_v3/veev3_skeleton.json", "curl_from": "wife", "hint": "humanoid"},
    "BrotherV2": {"glb": "D:/t/gen/npc4/brotherv2_ue.glb", "src": "D:/t/gen/npc4/YoungMan_ue.glb",
                  "skeleton": "D:/t/gen/npc4/brotherv2_skeleton.json", "curl_from": "accused", "hint": "humanoid"},
    "JudgeV2": {"glb": "D:/t/gen/judge/judgev2_ue.glb", "src": "D:/t/gen/judge/Judge_ue.glb",
                "skeleton": "D:/t/gen/judge/judgev2_skeleton.json", "curl_from": "accused", "hint": "humanoid"},
    "ElderMan": {"glb": "D:/t/gen/npc4/elderman_ue.glb", "src": "D:/t/gen/npc4/ElderlyMan_ue.glb",
                 "skeleton": "D:/t/gen/npc4/elderman_skeleton.json", "curl_from": "accused", "hint": "humanoid"},
    "ElderWoman": {"glb": "D:/t/gen/npc4/elderwoman_ue.glb", "src": "D:/t/gen/npc4/ElderlyWoman_ue.glb",
                   "skeleton": "D:/t/gen/npc4/elderwoman_skeleton.json", "curl_from": "wife", "hint": "humanoid"},
}
LOCK = r'''
import unreal
out = []
for p in ARGS["paths"]:
    a = unreal.load_asset(p)
    if a:
        a.set_editor_property("force_root_lock", True)
        unreal.EditorAssetLibrary.save_asset(p, only_if_is_dirty=False)
        out.append(p)
out
'''


def main(names):
    import shutil
    c = uemcp.Client(timeout=900)
    tmp_save = os.path.join(os.environ.get("TEMP", HERE), "prep_bodies_save_%d.py" % os.getpid())
    tmp_lock = os.path.join(os.environ.get("TEMP", HERE), "prep_bodies_lock_%d.py" % os.getpid())
    open(tmp_save, "w", encoding="utf-8").write(SAVE)
    open(tmp_lock, "w", encoding="utf-8").write(LOCK)
    try:
        meshes = {}
        for B in names:
            b = BODIES[B]
            shutil.copyfile(b["src"], b["glb"])         # the file name becomes the import's folder name
            subprocess.run([PY, os.path.join(REPO, "Handoff", "anim", "scripts", "glb_skeleton_json.py"), b["glb"], b["skeleton"]], check=True)
            r = call(c.tool, "EditorToolset.SkeletalMeshToolset.ImportFile",
                     {"folderPath": "/Game/Characters/" + B, "assetName": "SK_" + B, "sourceFile": b["glb"],
                      "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
            meshes[B] = [x["refPath"].split(".")[0] for x in r if x["refPath"].split(".")[0].endswith("/SK_" + B)][0]
            print(B, "imported", meshes[B], flush=True)
        print(call(c.python, os.path.join(HERE, "ue_figure_materials.py"),
                   {"meshes": meshes, "body_tex_hint": {B: BODIES[B]["hint"] for B in names}}), flush=True)
        for B in names:
            r = call(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "retarget.py"), {"body": B, "clips": CLIPS})
            print(B, "retarget", r.get("clips"), flush=True)
        call(c.python, tmp_save, {"folders": ["/Game/Characters/" + B for B in names] + ["/Game/Anim/" + B for B in names] + ["/Game/Look/Figure"]})
        for B in names:
            b = BODIES[B]
            for clip in ("Pistol_Aim", "Pistol_Walk", "Pistol_Fire"):
                subprocess.run([PY, os.path.join(REPO, "Handoff", "held", "scripts", "compose_grip.py"), "--body", B, "--src", clip,
                                "--all-frames", "--curl", "Pistol_R", "--curl-from", b["curl_from"], "--rot-only",
                                "--skeleton", b["skeleton"], "--dst", clip + "_Held"], check=True)
        paths = ["/Game/Anim/%s/A_%s" % (B, n) for B in names for n in list(CLIPS) + ["Pistol_Aim_Held", "Pistol_Walk_Held", "Pistol_Fire_Held"]]
        print("root locked", len(call(c.python, tmp_lock, {"paths": paths})), flush=True)
    finally:
        os.remove(tmp_save)
        os.remove(tmp_lock)
    print("ready", meshes)


if __name__ == "__main__":
    main(sys.argv[1:] or list(BODIES))
