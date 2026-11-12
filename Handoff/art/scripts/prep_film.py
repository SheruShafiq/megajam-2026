"""Get the human's characters ready to film in the probe: import each rigged GLB, give every material slot its rim
material and the body its outline, retarget an idle, a walk and the pistol aim onto it, and bake the aim with the
pistol curl (rotation only, so its own finger lengths stay).

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/prep_film.py

Bodies and sources are in BODIES below. Written during the jam (2026-11-13).
"""
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

PY = sys.executable
BODIES = {
    "WifeV2": {"glb": "D:/t/gen/wife_v2/wifev2_ue.glb", "skeleton": "D:/t/gen/wife_v2/wifev2_skeleton.json", "curl_from": "wife",
               "hint": "humanoid"},
    "ProtagonistV1": {"glb": "D:/t/gen/prot_v1/protagonistv1_ue.glb", "skeleton": "D:/t/gen/prot_v1/protagonistv1_skeleton.json",
                      "curl_from": "accused", "hint": "silhouette"},
}
SAVE = r'''
import unreal
for f in ARGS["folders"]:
    unreal.EditorAssetLibrary.save_directory(f, only_if_is_dirty=False, recursive=True)
"saved"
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
    c = uemcp.Client(timeout=900)
    tmp = os.path.join(HERE, "_save_tmp.py")
    open(tmp, "w", encoding="utf-8").write(SAVE)
    meshes = {}
    try:
        for B, b in BODIES.items():
            r = call(c.tool, "EditorToolset.SkeletalMeshToolset.ImportFile",
                     {"folderPath": "/Game/Characters/" + B, "assetName": "SK_" + B, "sourceFile": b["glb"],
                      "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
            mesh = [x["refPath"].split(".")[0] for x in r if x["refPath"].split(".")[0].endswith("/SK_" + B)][0]
            meshes[B] = mesh
            print(B, "imported", mesh, flush=True)
        print(call(c.python, os.path.join(HERE, "ue_figure_materials.py"),
                   {"meshes": meshes, "body_tex_hint": {B: b["hint"] for B, b in BODIES.items()}}), flush=True)
        for B in BODIES:
            r = call(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "retarget.py"),
                     {"body": B, "clips": {"Idle": "/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle",
                                           "Walk_F": "/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"}})
            print(B, "retarget", r.get("clips"), flush=True)
            r = call(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "retarget.py"),
                     {"body": B, "clips": {"Pistol_Aim": "/Game/Anim/Accused/A_Pistol_Aim"},
                      "source_mesh": "/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused", "source_name": "AccusedSrc"})
            print(B, "retarget", r.get("clips"), flush=True)
        call(c.python, tmp, {"folders": ["/Game/Characters/" + B for B in BODIES] + ["/Game/Anim/" + B for B in BODIES] + ["/Game/Look/Figure"]})
    finally:
        os.remove(tmp)
    for B, b in BODIES.items():
        subprocess.run([PY, os.path.join(REPO, "Handoff", "held", "scripts", "compose_grip.py"), "--body", B, "--src", "Pistol_Aim",
                        "--all-frames", "--curl", "Pistol_R", "--curl-from", b["curl_from"], "--rot-only", "--skeleton", b["skeleton"],
                        "--dst", "Pistol_Aim_Held"], check=True)
    print("ready", json.dumps(meshes))


if __name__ == "__main__":
    main()
