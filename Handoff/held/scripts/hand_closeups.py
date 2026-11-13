"""Close-ups of one hand holding a thing through a clip, the other forearm hidden so only that hand is seen: three
perspective cameras round the hand (outside, palm side, from above-front) at a few moments. For judging a grip by eye.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/hand_closeups.py --body JudgeV2 --clip GavelSeated_Hands --held Gavel:hand_r:judgev2
         --held Paper:hand_l:judgev2:l_paper --hand l
         [--times 0,1.0,1.33,1.67] [--out D:/t/judgecheck/hand_sheet.png]

Written during the jam (2026-11-13).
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
sys.path.insert(0, os.path.join(REPO, "Handoff", "anim", "scripts"))
import uemcp  # noqa: E402
from clip_film import patient  # noqa: E402

HIDE = r'''
import unreal
c = unreal.load_object(None, ARGS["component"])
c.hide_bone_by_name(ARGS["bone"], unreal.PhysBodyOp.PBO_NONE)
anim = unreal.load_asset(ARGS["anim"])
p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, ARGS["time"], unreal.AnimPoseEvaluationOptions())
t = unreal.AnimPoseExtensions.get_bone_pose(p, ARGS["at"], unreal.AnimPoseSpaces.WORLD)
v = t.translation
f = t.rotation.get_axis_z()     # the fingers' direction (hand space +Z)
n = t.rotation.get_axis_y()     # the palm's normal is -Y
s = t.rotation.get_axis_x()     # across the knuckles
[[v.x, v.y, v.z], [f.x, f.y, f.z], [n.x, n.y, n.z], [s.x, s.y, s.z]]
'''


def look(cam, tgt):
    d = [tgt[i] - cam[i] for i in range(3)]
    yaw = math.degrees(math.atan2(d[1], d[0]))
    pitch = math.degrees(math.atan2(d[2], math.hypot(d[0], d[1])))
    return {"pitch": pitch, "yaw": yaw, "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--clip", required=True)
    ap.add_argument("--held", action="append", required=True, help="Object:bone:gripbody[:gripkey], more than once for both hands")
    ap.add_argument("--hand", default="r", help="the hand photographed (the other forearm is hidden)")
    ap.add_argument("--times", default="0,1.0,1.33,1.67")
    ap.add_argument("--dist", type=float, default=38.0)
    ap.add_argument("--out", default="D:/t/judgecheck/hand_sheet.png")
    a = ap.parse_args()
    bone = "hand_" + a.hand
    other = "lowerarm_l" if a.hand == "r" else "lowerarm_r"
    c = uemcp.Client(timeout=300)
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (a.body, a.body.lower(), a.body)
    anim = "/Game/Anim/%s/A_%s" % (a.body, a.clip)
    grips = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))
    items = []
    for h in a.held:
        obj, hb, gb, *key = h.split(":")
        g = grips[gb][key[0] if key else ("r_fist" if hb.endswith("_r") else "l_fist")]
        items.append({"glb": os.path.join(REPO, "Handoff", "held", "meshes", obj + ".glb").replace("\\", "/"), "name": obj,
                      "bone": hb, "rot": g["rotation_xyzw"], "loc": g["location_cm"]})
    patient(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "ue_stage.py"), {"mesh": mesh})
    r = patient(c.python, os.path.join(HERE, "ue_held_shot.py"), {"mesh": mesh, "anim": anim, "items": items, "lamp": 3.0, "light_bone": bone})
    comp = r["actor"] + ".SkeletalMeshComponent0"
    world = next(w["world"] for w in patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "Editor")
    tmp = os.path.join(os.environ.get("TEMP", HERE), "hand_hide_%d.py" % os.getpid())
    open(tmp, "w", encoding="utf-8").write(HIDE)
    shots = []
    try:
        for t in [float(x) for x in a.times.split(",")]:
            patient(c.tool, "EditorToolset.ObjectToolset.SetProperties", {"instance": {"refPath": comp}, "values": json.dumps({
                "AnimationMode": "AnimationSingleNode", "AnimationData": {"AnimToPlay": anim + "." + anim.rsplit("/", 1)[1],
                "bSavedLooping": False, "bSavedPlaying": False, "SavedPosition": t, "SavedPlayRate": 1.0}})})
            hv, f, n, s = patient(c.python, tmp, {"component": comp, "bone": other, "anim": anim, "time": t, "at": "middle_01_" + bone[-1]})
            row = []
            # outside (back of the hand), palm side, and from beyond the fingertips
            for name, d in (("back", [n[i] for i in range(3)]), ("palm", [-n[i] for i in range(3)]), ("tips", [f[i] + 0.3 * n[i] for i in range(3)])):
                L = math.sqrt(sum(x * x for x in d))
                cam = [hv[i] + d[i] / L * a.dist for i in range(3)]
                p = os.path.join(os.environ.get("TEMP", HERE), "hand_%s_%.2f.png" % (name, t))
                patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": {
                    "location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, hv), "projectionMode": "Perspective", "fOV": 35.0},
                    "mode": "Lit", "options": {"width": 420, "height": 420, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=p)
                row.append(p)
            rp = os.path.join(os.environ.get("TEMP", HERE), "hand_row_%.2f.png" % t)
            subprocess.run(["magick"] + row + ["+append", "-gravity", "NorthWest", "-fill", "white", "-pointsize", "20",
                            "-annotate", "+8+6", "%.2f s   back | palm | fingertips" % t, rp], check=True)
            shots.append(rp)
    finally:
        os.remove(tmp)
    subprocess.run(["magick"] + shots + ["-append", a.out], check=True)
    print("sheet:", a.out)


if __name__ == "__main__":
    main()
