"""Film a retargeted clip on its body in a probe editor, every frame, from up to three angles side by side, and
join the frames into an MP4 that plays at the clip's real speed (for a person to judge motion; a contact sheet is
not enough).

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/anim/scripts/clip_film.py --body JudgeV2 --clip GavelStrike [--fps 30] [--views threequarter,side,front]
         [--slow 1.0] [--out Handoff/anim/films/JudgeV2_GavelStrike.mp4]

Uses the same stage and posing as shoot.py (ue_stage.py; the clip is set on the body as a single-node animation at
each time). Orthographic views. --slow 0.5 also writes a half-speed copy. --held puts a held model in a hand
(ue_held_shot.py, the game's fist grip); --centre and --width frame a close-up. Written during the jam (2026-11-13).
"""
import argparse
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

VIEWS = {
    "side": {"offset": (-600.0, 0.0, 95.0), "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
    "front": {"offset": (0.0, 600.0, 95.0), "rotation": {"pitch": 0.0, "yaw": -90.0, "roll": 0.0}},
    "threequarter": {"offset": (-424.0, 424.0, 160.0), "rotation": {"pitch": -8.0, "yaw": -45.0, "roll": 0.0}},
}


def patient(fn, *args, **kw):
    """The editor refuses tools while it runs a slow task (shader compiles after a capture): wait and ask again."""
    import time
    for _ in range(120):
        try:
            return fn(*args, **kw)
        except RuntimeError as e:
            if "slow task" not in str(e):
                raise
            time.sleep(3)
    raise RuntimeError("the editor stayed busy")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--clip", required=True)
    ap.add_argument("--fps", type=int, default=30)
    ap.add_argument("--views", default="threequarter,side,front")
    ap.add_argument("--width", type=float, default=260.0)
    ap.add_argument("--size", type=int, default=540)
    ap.add_argument("--slow", type=float, default=0.0, help="also write a copy at this fraction of real speed")
    ap.add_argument("--out")
    ap.add_argument("--held", action="append", default=[],
                    help="Object:bone:gripbody, e.g. Gavel:hand_r:faceless: the model from Handoff/held/meshes attached at that body's fist grip")
    ap.add_argument("--centre", default="0,0,0", help="x,y,z cm added to every camera (to frame a close-up)")
    a = ap.parse_args()
    c = uemcp.Client(timeout=300)
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (a.body, a.body.lower(), a.body)
    actor = c.python(os.path.join(HERE, "ue_stage.py"), {"mesh": mesh})["body"]
    component = actor + ".SkeletalMeshComponent0"
    if a.held:
        grips = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))
        items = []
        for h in a.held:
            obj, bone, gb, *key = h.split(":")   # a fourth field names the grip (l_paper); else the fist
            g = grips[gb][key[0] if key else ("r_fist" if bone.endswith("_r") else "l_fist")]
            items.append({"glb": os.path.join(REPO, "Handoff", "held", "meshes", obj + ".glb").replace("\\", "/"),
                          "name": obj, "bone": bone, "rot": g["rotation_xyzw"], "loc": g["location_cm"]})
        print(patient(c.python, os.path.join(REPO, "Handoff", "held", "scripts", "ue_held_shot.py"),
                      {"mesh": mesh, "anim": "/Game/Anim/%s/A_%s" % (a.body, a.clip), "items": items}))
    cx, cy, cz = (float(v) for v in a.centre.split(","))
    world = next(w["world"] for w in patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "Editor")
    anim = "/Game/Anim/%s/A_%s" % (a.body, a.clip)
    length = patient(c.python, os.path.join(HERE, "ue_measure.py"), {"anim": anim, "samples": 2})["length"]
    frames = int(round(length * a.fps)) + 1
    tmp = os.path.join(REPO, "Handoff", "anim", "films", "_frames")
    shutil.rmtree(tmp, ignore_errors=True)
    os.makedirs(tmp, exist_ok=True)   # rmtree leaves the folder if a shell sits in it
    for f in os.listdir(tmp):
        os.remove(os.path.join(tmp, f))
    views = a.views.split(",")
    for k in range(frames):
        t = min(k / float(a.fps), length)
        patient(c.tool, "EditorToolset.ObjectToolset.SetProperties", {"instance": {"refPath": component}, "values": json.dumps({
            "AnimationMode": "AnimationSingleNode", "AnimationData": {"AnimToPlay": anim + "." + anim.rsplit("/", 1)[1],
            "bSavedLooping": False, "bSavedPlaying": False, "SavedPosition": t, "SavedPlayRate": 1.0}})})
        for view in views:
            s = VIEWS[view]
            cam = {"location": {"x": s["offset"][0] + cx, "y": s["offset"][1] + cy, "z": s["offset"][2] + cz}, "rotation": s["rotation"],
                   "projectionMode": "Orthographic", "orthoWidth": a.width}
            patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": cam, "mode": "Lit",
                   "options": {"width": a.size, "height": a.size, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                   save_to=os.path.join(tmp, "%s_%04d.png" % (view, k)))
        if k % 15 == 0:
            print("frame %d/%d" % (k, frames), flush=True)
    # side by side, with the time written on each frame
    for k in range(frames):
        parts = [os.path.join(tmp, "%s_%04d.png" % (v, k)) for v in views]
        subprocess.run(["magick"] + parts + ["+append", "-gravity", "NorthWest", "-fill", "white", "-pointsize", "22",
                        "-annotate", "+10+8", "%s  %s  %.2f s   (%s)" % (a.body, a.clip, k / float(a.fps), ", ".join(views)),
                        os.path.join(tmp, "row_%04d.png" % k)], check=True)
    out = a.out or os.path.join(REPO, "Handoff", "anim", "films", "%s_%s.mp4" % (a.body, a.clip))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    enc = ["-c:v", "libx264", "-pix_fmt", "yuv420p", "-vf", "pad=ceil(iw/2)*2:ceil(ih/2)*2", "-crf", "18"]
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(a.fps), "-i", os.path.join(tmp, "row_%04d.png")] + enc + [out], check=True)
    print("film:", out)
    if a.slow:
        slow = out.replace(".mp4", "_%dpct.mp4" % round(a.slow * 100))
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(a.fps * a.slow), "-i", os.path.join(tmp, "row_%04d.png")]
                       + enc + ["-r", str(a.fps), slow], check=True)
        print("slow:", slow)


if __name__ == "__main__":
    main()
