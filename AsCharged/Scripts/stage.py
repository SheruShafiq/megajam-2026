"""Pose stage: hold the accused and the other fighter on chosen poses in the duel frame, and photograph it.

  python AsCharged/Scripts/stage.py --pairs "Parry:E_Strike,Deflect:E_Thrown" [--gap 150] [--bake] [--stop]

Each pair is <accused pose>:<fighter pose>. Play mode is started if needed and left running, so the
loop for writing a pose is: edit Poses/fighter.json, run this with --bake, look at the sheet.
--bake solves the pose set again for both bodies first (the game shows the new keys at once).
The sheet goes to devlog/poses/stage.png unless --out is given.
Written during the jam (2026-11-12).
"""
import argparse
import base64
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import sheet  # noqa: E402
import uemcp  # noqa: E402


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--pairs", required=True)
    parser.add_argument("--gap", type=float, default=150.0)
    parser.add_argument("--who", type=int, default=0, help="who stands opposite: 0 the wife's body with a sword, 1 the brother with a pistol")
    parser.add_argument("--bake", action="store_true")
    parser.add_argument("--stop", action="store_true", help="leave the stage and stop play mode afterwards")
    parser.add_argument("--out", default=os.path.join(REPO, "devlog", "poses", "stage.png"))
    parser.add_argument("--resolution", type=int, default=1280)
    parser.add_argument("--cols", type=int, default=3)
    parser.add_argument("--cell", type=int, default=640)
    parser.add_argument("--crop", default="0.18,0.12,0.82,0.88", help="left,top,right,bottom of each frame to keep")
    opts = parser.parse_args()

    pose_set = os.path.join(REPO, "AsCharged", "Poses", "fighter.json")
    if opts.bake:
        for body in ("accused", "wife", "brother", "faceless"):
            result = subprocess.run([sys.executable, os.path.join(HERE, "bake_poses.py"), "--set", pose_set, "--body", body, "--no-shots"],
                                    capture_output=True, text=True)
            for line in (result.stdout + result.stderr).splitlines():
                if "beyond reach" in line or "Error" in line or "Traceback" in line or "header: rewritten" in line:
                    print(f"[{body}] {line}")
    with open(pose_set, "r", encoding="utf-8") as handle:
        names = [pose["name"] for pose in json.load(handle)["poses"]]

    client = uemcp.Client(timeout=120)

    def console(command):
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})

    if not client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
        time.sleep(1.5)
    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "PIE")
    console("ac.Beat 0")            # the practice room: the film's own beats would fight the stage
    console(f"ac.StageWho {opts.who}")
    console(f"ac.StageGap {opts.gap}")
    shots_dir = os.path.join(os.path.dirname(opts.out), "_stage")
    os.makedirs(shots_dir, exist_ok=True)
    frames, labels = [], []
    for pair in opts.pairs.split(","):
        mine, theirs = pair.split(":")
        console(f"ac.StagePoseA {names.index(mine)}")
        console(f"ac.StagePoseB {names.index(theirs)}")
        time.sleep(0.35)
        result = client.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "CaptureGameViewport",
            "arguments": {"world": world, "maxResolution": opts.resolution}}})
        path = os.path.join(shots_dir, f"{mine}_vs_{theirs}.png")
        for block in result.get("content", []):
            if block.get("type") == "image":
                with open(path, "wb") as handle:
                    handle.write(base64.b64decode(block["data"]))
                frames.append(path)
                labels.append(f"{mine} / {theirs}")
    crop = [float(v) for v in opts.crop.split(",")] if opts.crop else None
    print("sheet:", sheet.build(frames, opts.out, opts.cols, opts.cell, labels, crop))
    if opts.stop:
        console("ac.StagePoseA -1")
        console("ac.StagePoseB -1")
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})


if __name__ == "__main__":
    main()
