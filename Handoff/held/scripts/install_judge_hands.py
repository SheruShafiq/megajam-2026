"""Put the judge's own hands into the game (Nov 13): his finger curls as one-frame clips in /Game/Anim/Judge (the game
looks there before his donor's, ACFighter::SetBody), and the page he reads from as /Game/Props/Held/Paper.

  python Handoff/held/scripts/install_judge_hands.py          (the game's editor, port 18059)

Curls from Handoff/held/grip_curls.json -> judgev2 (hinge_curl.py): Gavel_R (a fist round the handle) and Paper_L (a
light pinch), Rest_L/R (an empty hand, relaxed: his clips leave it splayed). The grip points are in the code (ACFighter.cpp). Then save with AsCharged/Scripts/save_all.py.
Written during the jam (2026-11-13).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402
sys.path.insert(0, os.path.join(REPO, "Handoff", "anim", "scripts"))
from clip_film import patient  # noqa: E402  (waits out the editor's slow tasks)


def main():
    c = uemcp.Client(timeout=600)
    curls = json.load(open(os.path.join(REPO, "Handoff", "held", "grip_curls.json"), encoding="utf-8"))["poses"]["judgev2"]
    r = patient(c.python, os.path.join(HERE, "ue_write_grips.py"), {
        "body": "judge", "mesh": "/Game/Characters/Faceless/judgev2_ue/SkeletalMeshes/SK_JudgeV2.SK_JudgeV2",
        "poses": {k: curls[k] for k in ("Gavel_R", "Paper_L", "Rest_L", "Rest_R")}})
    print("curls", r)
    result = patient(c.tool, "EditorToolset.StaticMeshToolset.ImportFile", {
        "folderPath": "/Game/Props/Held", "assetName": "SM_HeldPaper",
        "sourceFile": os.path.join(REPO, "Handoff", "held", "meshes", "Paper.glb").replace("\\", "/"), "bReplaceExisting": True})
    print("paper", [x["refPath"] for x in result])


if __name__ == "__main__":
    main()
