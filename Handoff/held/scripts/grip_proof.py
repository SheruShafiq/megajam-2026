"""Prove a newly rigged body takes the existing finger curls and grips: import it into the probe, write a curl clip on
its own skeleton from another body's curl (grip_curls.json), find its fist, hold the fitted object there and
photograph the hand from three sides.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/grip_proof.py --glb D:/t/gen/wife_v2/wifev2_ue.glb --body WifeV2 --curl-from wife
         --curl Pistol_R --object Pistol --grip-from wife [--sheet Handoff/held/sheet/wifev2_pistol.png]

The grip is the curl-donor body's r_fist rotation with the location moved by the same rule as the r_fist fits
(x + 0.2, y - 1.9, z * 0.685 of the measured fist centre, ue_fist_centre.py). Written during the jam (2026-11-12).
"""
import argparse
import json
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402
from held_closeups import call, look  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--glb", required=True)
    ap.add_argument("--body", required=True)
    ap.add_argument("--curl-from", default="wife")
    ap.add_argument("--curl", default="Pistol_R")
    ap.add_argument("--object", default="Pistol")
    ap.add_argument("--grip-from", default="wife")
    ap.add_argument("--sheet")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    B = a.body
    folder = "/Game/Characters/" + B
    base = os.path.splitext(os.path.basename(a.glb))[0]
    r = call(c.tool, "EditorToolset.SkeletalMeshToolset.ImportFile",
             {"folderPath": folder, "assetName": "SK_" + B, "sourceFile": a.glb.replace("\\", "/"), "bImportAnimations": False,
              "bCreatePhysicsAsset": False, "bReplaceExisting": True})
    mesh = [x["refPath"].split(".")[0] for x in r if x["refPath"].split(".")[0].endswith("/SK_" + B)][0]
    curls = json.load(open(os.path.join(REPO, "Handoff", "held", "grip_curls.json"), encoding="utf-8"))["poses"][a.curl_from]
    # rotation only: the bones keep this body's own finger lengths (the curl's positions are the donor's)
    own = call(c.python, os.path.join(HERE, "ue_ref_local.py"), {"mesh": mesh, "bones": list(curls[a.curl])})
    pose = {b: {"rot": v["rot"], "pos": own[b]} for b, v in curls[a.curl].items()}
    made = call(c.python, os.path.join(HERE, "ue_write_grips.py"), {"body": B.lower(), "mesh": mesh, "poses": {a.curl: pose}})
    anim = made[0]
    side = "r" if a.curl.endswith("_R") else "l"
    fc = call(c.python, os.path.join(HERE, "ue_fist_centre.py"), {"anim": anim, "side": side})["fist_centre"]
    g = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))[a.grip_from]["r_fist" if side == "r" else "l_fist"]
    loc = [fc[0] + 0.2, fc[1] - 1.9, fc[2] * 0.685]
    print("fist centre", fc, "-> grip location", [round(v, 2) for v in loc])
    call(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "ue_stage.py"), {"mesh": mesh})
    glb = os.path.join(REPO, "Handoff", "held", "meshes", a.object + ".glb").replace("\\", "/")
    r = call(c.python, os.path.join(HERE, "ue_held_shot.py"), {"mesh": mesh, "anim": anim, "time": 0.0, "light_bone": "hand_" + side,
                                                               "items": [{"glb": glb, "name": a.object, "bone": "hand_" + side, "rot": g["rotation_xyzw"], "loc": loc}]})
    call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
        "instance": {"refPath": r["actor"] + ".SkeletalMeshComponent0"},
        "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
            "AnimToPlay": anim + "." + anim.rsplit("/", 1)[1], "bSavedLooping": False, "bSavedPlaying": False,
            "SavedPosition": 0.0, "SavedPlayRate": 1.0}})})
    worlds = call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    h = r["hand_" + side]
    sgn = 1 if side == "l" else -1
    files = []
    tmp = os.path.join(REPO, "Handoff", "held", "sheet", "_frames")
    os.makedirs(tmp, exist_ok=True)
    for view, off in (("outside", (sgn * 90.0, 30.0, 10.0)), ("front", (sgn * 20.0, 100.0, 10.0)), ("palm side", (-sgn * 40.0, 80.0, 25.0))):
        cam = [h[0] + off[0], h[1] + off[1], h[2] + off[2] - 6]
        tgt = [h[0], h[1], h[2] - 6]
        f = os.path.join(tmp, "%s_%s_%s.png" % (B, a.object, view.replace(" ", "_")))
        call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
            "world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, tgt),
                                       "projectionMode": "Perspective", "fOV": math.degrees(2 * math.atan(16 / math.dist(cam, tgt)))},
            "mode": "Lit", "options": {"width": 480, "height": 480, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=f)
        files += ["-label", view, f]
    sheet = a.sheet or os.path.join(REPO, "Handoff", "held", "sheet", "%s_%s_grip.png" % (B.lower(), a.object.lower()))
    subprocess.run(["magick", "montage"] + files + ["-tile", "3x", "-geometry", "+2+2", "-pointsize", "15", "-background", "#222",
                                                    "-fill", "white", "-title", "%s: %s curl (from the %s's values) and %s at the fitted grip" % (B, a.curl, a.curl_from, a.object), sheet], check=True)
    print("sheet", sheet, "grip", loc)


if __name__ == "__main__":
    main()
