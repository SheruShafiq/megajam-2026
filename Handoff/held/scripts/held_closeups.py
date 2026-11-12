"""Close-ups of a held object in the hand, per body, in the game's Aim and Idle poses, from two sides.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/held/scripts/held_closeups.py --object Pistol --bodies accused,brother,wife [--poses Aim,Idle]

Per body: builds A_Look_<Pose> from fighter.json (make_moves.py, look_moves.json), bakes the object's finger curl
over it (compose_grip.py -> A_Look_<Pose>_<Object>), stages it with the fitted model attached to hand_r at that
body's grip (grips.json), and photographs the hand from the thumb side and the palm side (orthographic, 40 cm wide,
lit). Sheet: Handoff/held/sheet/closeup_<Object>.png. Written during the jam (2026-11-12).
"""
import argparse
import json
import math
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

PY = sys.executable


def call(fn, *a, **k):
    for _ in range(60):
        try:
            return fn(*a, **k)
        except RuntimeError as e:
            if "slow task" in str(e) or "in flight" in str(e):
                time.sleep(10)
                continue
            raise


def look(cam, target):
    d = [t - c for t, c in zip(target, cam)]
    yaw = math.degrees(math.atan2(d[1], d[0]))
    pitch = math.degrees(math.atan2(d[2], math.hypot(d[0], d[1])))
    return {"pitch": pitch, "yaw": yaw, "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--object", default="Pistol")
    ap.add_argument("--bodies", default="accused,brother,wife")
    ap.add_argument("--poses", default="Aim,Idle")
    ap.add_argument("--hand", default="r")
    ap.add_argument("--width", type=float, default=40.0)
    ap.add_argument("--skip-bake", action="store_true")
    ap.add_argument("--mesh-name", help="fitted model to hold (Handoff/held/meshes/<name>.glb), default the object")
    ap.add_argument("--grip-key", help="which grips.json entry per body (e.g. r_fist); default: the hand (r or l)")
    ap.add_argument("--sheet-name", help="file name of the sheet (default closeup_<Object>.png)")
    ap.add_argument("--grip-loc", help="x,y,z cm: try a grip location in place of grips.json's")
    a = ap.parse_args()
    c = uemcp.Client(timeout=900)
    grips = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))
    glb = os.path.join(REPO, "Handoff", "held", "meshes", (a.mesh_name or a.object) + ".glb").replace("\\", "/")
    out = os.path.join(REPO, "Handoff", "held", "sheet")
    tmp = os.path.join(out, "_frames")
    os.makedirs(tmp, exist_ok=True)
    bone = "hand_" + a.hand
    files = []
    for body in a.bodies.split(","):
        B = body.capitalize()
        mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (B, body, B)
        if not a.skip_bake and any("@" not in p for p in a.poses.split(",")):
            subprocess.run([PY, os.path.join(REPO, "Handoff", "anim", "scripts", "make_moves.py"), "--moves",
                            os.path.join(REPO, "Handoff", "held", "look_moves.json"), "--body", body], check=True)
        call(c.python, os.path.join(REPO, "Handoff", "anim", "scripts", "ue_stage.py"), {"mesh": mesh})
        worlds = call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
        world = next(w["world"] for w in worlds if w["worldType"] == "Editor")
        for pose in a.poses.split(","):
            # "Clip@seconds" takes a frame of an existing clip (A_<Clip>) instead of a fighter.json pose
            src, t = (pose.split("@")[0], pose.split("@")[1]) if "@" in pose else ("Look_" + pose, "0")
            dst = ("Look_%s_%s_%s" % (src, t.replace(".", "_"), a.object)) if "@" in pose else "Look_%s_%s" % (pose, a.object)
            if not a.skip_bake:
                subprocess.run([PY, os.path.join(HERE, "compose_grip.py"), "--body", B, "--src", src, "--time", t,
                                "--curl", "%s_%s" % (a.object, a.hand.upper()), "--dst", dst]
                               + (["--roll-hand", "180"] if pose == "Aim" else []), check=True)   # the Aim pose holds the hand thumb-down
            g = dict(grips[body][a.grip_key or a.hand])
            if a.grip_loc:
                g["location_cm"] = [float(v) for v in a.grip_loc.split(",")]
            r = call(c.python, os.path.join(HERE, "ue_held_shot.py"), {
                "mesh": mesh, "anim": "/Game/Anim/%s/A_%s" % (B, dst), "time": 0.0,
                "items": [{"glb": glb, "name": a.mesh_name or a.object, "bone": bone, "rot": g["rotation_xyzw"], "loc": g["location_cm"]}]})
            h = r[bone]
            # pose the staged body the way shoot.py does (the editor world shows SavedPosition, not a Python override)
            anim = "/Game/Anim/%s/A_%s" % (B, dst)
            call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
                "instance": {"refPath": r["actor"] + ".SkeletalMeshComponent0"},
                "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                    "AnimToPlay": anim + "." + anim.rsplit("/", 1)[1], "bSavedLooping": False,
                    "bSavedPlaying": False, "SavedPosition": 0.0, "SavedPlayRate": 1.0}})})
            print(body, pose, r)
            # thumb side: from the body's right and a little above; palm side: from in front-left, below the hand
            for view, off in (("thumb side", (-110.0, 20.0, 15.0)), ("front", (-25.0, 110.0, 10.0)), ("palm side", (80.0, 50.0, 20.0))):
                cam = [h[0] + off[0], h[1] + off[1], h[2] + off[2]]
                f = os.path.join(tmp, "%s_%s_%s_%s.png" % (a.object, body, pose, view))
                call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
                    "world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, h),
                                               "projectionMode": "Perspective", "fOV": math.degrees(2 * math.atan(a.width / 2 / math.dist(cam, h)))},
                    "mode": "Lit", "options": {"width": 420, "height": 420, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                    save_to=f)
                files.append((f, "%s %s %s" % (body, pose, view)))
    cols = len(a.poses.split(",")) * 3
    sheet = os.path.join(out, a.sheet_name or "closeup_%s.png" % a.object)
    args = ["magick", "montage"]
    for f, label in files:
        args += ["-label", label, f]
    args += ["-tile", "%dx" % cols, "-geometry", "+2+2", "-pointsize", "15", "-background", "#222", "-fill", "white",
             "-title", "%s in the %s hand: grip per body, finger curl baked" % (a.object, "right" if a.hand == "r" else "left"), sheet]
    subprocess.run(args, check=True)
    print("sheet", sheet)


if __name__ == "__main__":
    main()
