"""Film a figure whose cloth simulates (cloth moves only while the world runs): the stage is built in the editor, each
body set to play a clip on a loop, then play-in-editor starts, time is slowed, and frames are captured from the running
world with a fixed camera. Each frame's game time is read, so the video plays at the real speed of the action.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/film_cloth.py --out Handoff/art/clyde_coat_cloth.mp4 [--clip Walk_F] [--seconds 4]
      [--slomo 0.25] [--body ClydeV2] [--cam side|front|three] [--held Gavel:hand_r:judgev2] [--loop 0]

--held puts a model from /Game/Held in a hand at that body's fist grip (Handoff/held/grips.json); --loop 0 plays the
clip once and holds its last frame (a strike, not a walk cycle).

Never while a packaged game runs (the caller checks). Written during the jam (2026-11-13).
"""
import argparse
import json
import math
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
from film_figures import BODIES, LAMPS, O, FLOOR_Z, call, look, uemcp  # noqa: E402

GT = r'''
import unreal
w = [x for x in unreal.EditorLevelLibrary.get_pie_worlds(False)] if hasattr(unreal.EditorLevelLibrary, "get_pie_worlds") else []
w = w or [unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()]
unreal.GameplayStatics.get_time_seconds(w[0]) if w and w[0] else -1.0
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--clip", default="Walk_F")
    ap.add_argument("--seconds", type=float, default=4.0)
    ap.add_argument("--slomo", type=float, default=0.25)
    ap.add_argument("--body", default="ClydeV2")
    ap.add_argument("--cam", default="three")
    ap.add_argument("--width", type=int, default=1280)
    ap.add_argument("--held", help="Object:bone:gripbody, e.g. Gavel:hand_r:judgev2")
    ap.add_argument("--loop", type=int, default=1)
    ap.add_argument("--dist", type=float, default=560.0, help="camera distance, cm")
    ap.add_argument("--aim", type=float, default=92.0, help="height looked at, cm (a seated figure: about 75)")
    a = ap.parse_args()
    c = uemcp.Client(timeout=600)
    bodies = [dict(b, at=[0, 0]) for b in BODIES if b["label"] == a.body] or [{
        "label": a.body, "mesh": "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (a.body, a.body.lower(), a.body),
        "at": [0, 0], "yaw": 0, "outline": "/Game/Look/Figure/MI_%s_Outline" % a.body}]
    if a.held:
        obj, bone, gb = a.held.split(":")
        g = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))[gb]["r_fist" if bone.endswith("_r") else "l_fist"]
        for b in bodies:
            b["held"] = {"mesh": "/Game/Held/%s/%s/StaticMeshes/%s" % (obj, obj, obj), "bone": bone,
                         "loc": g["location_cm"], "rot": g["rotation_xyzw"], "visible": True}
    st = call(c.python, os.path.join(HERE, "ue_figure_stage.py"), {"origin": O, "bodies": bodies, "lamps": LAMPS, "dark": True,
                                                                     "floor": "/Game/Look/MI_FloorWood", "floor_z": FLOOR_Z})
    anim = "/Game/Anim/%s/A_%s" % (a.body, a.clip)
    call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
        "instance": {"refPath": st["bodies"][a.body] + ".SkeletalMeshComponent0"},
        "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
            "AnimToPlay": anim + "." + anim.rsplit("/", 1)[1], "bSavedLooping": bool(a.loop), "bSavedPlaying": True,
            "SavedPosition": 0.0, "SavedPlayRate": 1.0}})})
    gt_file = os.path.join(os.environ.get("TEMP", HERE), "film_cloth_gt_%d.py" % os.getpid())
    open(gt_file, "w", encoding="utf-8").write(GT)
    frames_dir = os.path.join(os.path.dirname(os.path.abspath(a.out)), "_cloth")
    shutil.rmtree(frames_dir, ignore_errors=True)
    os.makedirs(frames_dir)
    yaw = {"side": 90.0, "front": 0.0, "three": 45.0, "back": 180.0}[a.cam]
    r = a.dist
    cam = [O[0] + r * math.sin(math.radians(yaw)), O[1] + r * math.cos(math.radians(yaw)), O[2] + a.aim + 23]
    tgt = [O[0], O[1], O[2] + a.aim]
    call(c.tool, "EditorToolset.EditorAppToolset.StartPIE", {})
    times = []
    try:
        call(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "slomo %g" % a.slomo})
        worlds = call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
        world = next(w["world"] for w in worlds if w["worldType"] in ("PIE", "Game"))
        t0 = None
        i = 0
        while True:
            g = float(call(c.python, gt_file, {}))
            t0 = g if t0 is None else t0
            if g - t0 > a.seconds:
                break
            f = os.path.join(frames_dir, "f_%04d.png" % i)
            call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
                "world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, tgt),
                                           "projectionMode": "Perspective", "fOV": 40.0},
                "mode": "Lit", "options": {"width": a.width, "height": a.width * 9 // 16, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                save_to=f)
            times.append(g - t0)
            i += 1
    finally:
        call(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "slomo 1"})
        call(c.tool, "EditorToolset.EditorAppToolset.StopPIE", {})
        os.remove(gt_file)
    # the video at the action's real speed: each frame held for its share of game time (ffmpeg concat with durations)
    lst = os.path.join(frames_dir, "list.txt")
    with open(lst, "w") as fh:
        for k in range(len(times)):
            d = (times[k + 1] - times[k]) if k + 1 < len(times) else 1 / 15
            fh.write("file 'f_%04d.png'\nduration %.4f\n" % (k, max(d, 1 / 60)))
        fh.write("file 'f_%04d.png'\n" % (len(times) - 1))
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", lst, "-vf", "fps=30",
                    "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "18", os.path.abspath(a.out)], check=True)
    print("CLOTH video %s: %d frames over %.2f s of game time" % (a.out, len(times), times[-1] if times else 0))


if __name__ == "__main__":
    main()
