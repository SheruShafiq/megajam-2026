"""Photograph retargeted clips in the probe editor and tile each into a contact sheet.

  set UE_MCP_URL=http://127.0.0.1:18079/mcp
  python Handoff/anim/scripts/shoot.py --body Accused --clips Idle,Walk_F [--frames 6] [--views side,front]

Writes Handoff/anim/sheets/<Body>_<Clip>.png: one row per view, one column per sampled time, plus the
numbers from ue_measure.py (lowest foot height, hand-to-hip distance) in Handoff/anim/sheets/<Body>_<Clip>.json.
Written during the jam (2026-11-12).
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

VIEWS = {
    "side": {"offset": (-600.0, 0.0, 95.0), "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
    "front": {"offset": (0.0, 600.0, 95.0), "rotation": {"pitch": 0.0, "yaw": -90.0, "roll": 0.0}},
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", default="Accused")
    ap.add_argument("--clips", required=True)
    ap.add_argument("--frames", type=int, default=6)
    ap.add_argument("--views", default="side,front")
    ap.add_argument("--width", type=float, default=260.0)
    a = ap.parse_args()
    client = uemcp.Client(timeout=300)
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (a.body, a.body.lower(), a.body)
    actor = client.python(os.path.join(HERE, "ue_stage.py"), {"mesh": mesh})["body"]
    component = actor + ".SkeletalMeshComponent0"
    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    out = os.path.join(REPO, "Handoff", "anim", "sheets")
    tmp = os.path.join(out, "_frames")
    os.makedirs(tmp, exist_ok=True)
    for clip in a.clips.split(","):
        anim = "/Game/Anim/%s/A_%s" % (a.body, clip)
        m = client.python(os.path.join(HERE, "ue_measure.py"), {"anim": anim, "samples": 12})
        with open(os.path.join(out, "%s_%s.json" % (a.body, clip)), "w", encoding="utf-8") as f:
            json.dump(m, f, indent=1)
        length = m["length"]
        files = []
        for view in a.views.split(","):
            for k in range(a.frames):
                t = length * k / max(a.frames - 1, 1) if length > 0 else 0.0
                client.tool("EditorToolset.ObjectToolset.SetProperties", {
                    "instance": {"refPath": component},
                    "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                        "AnimToPlay": anim + "." + anim.rsplit("/", 1)[1], "bSavedLooping": False,
                        "bSavedPlaying": False, "SavedPosition": t, "SavedPlayRate": 1.0}})})
                s = VIEWS[view]
                cam = {"location": {"x": s["offset"][0], "y": s["offset"][1], "z": s["offset"][2]},
                       "rotation": s["rotation"], "projectionMode": "Orthographic", "orthoWidth": a.width}
                f = os.path.join(tmp, "%s_%s_%s_%d.png" % (a.body, clip, view, k))
                client.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {
                    "world": world, "camera": cam, "mode": "Lit",
                    "options": {"width": 360, "height": 360, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                    save_to=f)
                files.append((f, "%s %.2fs" % (view, t)))
        sheet = os.path.join(out, "%s_%s.png" % (a.body, clip))
        args = ["magick", "montage"]
        for f, label in files:
            args += ["-label", label, f]
        args += ["-tile", "%dx" % a.frames, "-geometry", "+2+2", "-pointsize", "14", "-background", "#222", "-fill", "white",
                 "-title", "%s  %s  (%.2f s)" % (a.body, clip, length), sheet]
        subprocess.run(args, check=True)
        low = min(r["lowest_foot_z"] for r in m["rows"])
        high = max(r["lowest_foot_z"] for r in m["rows"])
        hips = min(min(r["hand_to_hip_l"], r["hand_to_hip_r"]) for r in m["rows"])
        print("%-12s %.2fs  lowest foot z %.1f..%.1f cm  closest hand to hip %.1f cm  -> %s" % (clip, length, low, high, hips, sheet))


if __name__ == "__main__":
    main()
