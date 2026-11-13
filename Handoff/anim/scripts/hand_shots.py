"""Close-ups of one hand of a tagged body in play, cameras placed from the hand bone itself (the body may move):
from the body's outside, from the front, and from above.

  python Handoff/anim/scripts/hand_shots.py --tag Wife --bone hand_r --pre "ac.VeeGuard Mx_KnifeIdleB" ...
         --console "ac.Beat 11" --settle 3 --out <sheet.png> [--dist 35] [--label text]

Console commands in --pre run before play starts (switches read at play start), --console after. Written during the
jam (2026-11-13, claude-anim), when Vee's knife grip was reworked.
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

WHERE = r'''
import unreal, json
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
out = {}
found = list(unreal.GameplayStatics.get_all_actors_with_tag(w, ARGS["tag"]))
if ARGS["tag"] == "player":   # the player's body has no tag
    found = [unreal.GameplayStatics.get_player_pawn(w, 0)]
for a in found:
    m = a.get_component_by_class(unreal.SkeletalMeshComponent)
    h = m.get_socket_location(ARGS["bone"])
    f = a.get_actor_forward_vector()
    r = a.get_actor_right_vector()
    out = {"hand": [h.x, h.y, h.z], "fwd": [f.x, f.y, f.z], "right": [r.x, r.y, r.z]}
    break
json.dumps(out)
'''


def look(cam, tgt):
    d = [tgt[i] - cam[i] for i in range(3)]
    yaw = math.degrees(math.atan2(d[1], d[0]))
    pitch = math.degrees(math.atan2(d[2], math.hypot(d[0], d[1])))
    return {"pitch": pitch, "yaw": yaw, "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--bone", default="hand_r")
    ap.add_argument("--pre", action="append", default=[])
    ap.add_argument("--console", action="append", default=[])
    ap.add_argument("--settle", type=float, default=3.0)
    ap.add_argument("--dist", type=float, default=35.0)
    ap.add_argument("--label", default="")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    c = uemcp.Client(timeout=120)
    for cmd in a.pre:
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": cmd})
    c.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(4)
    for cmd in a.console:
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": cmd})
    time.sleep(a.settle)
    c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale 0.02"})
    tmp = os.path.join(os.environ.get("TEMP", HERE), "hand_where_%d.py" % os.getpid())
    open(tmp, "w").write(WHERE)
    files = []
    try:
        s = c.python(tmp, {"tag": a.tag, "bone": a.bone})
        s = s if isinstance(s, dict) else json.loads(s)
        h, f, r = s["hand"], s["fwd"], s["right"]
        world = next(w["world"] for w in c.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "PIE")
        views = {"outside": [h[i] + r[i] * a.dist for i in range(3)], "front": [h[i] + f[i] * a.dist for i in range(3)],
                 "above": [h[0] + f[0] * 8, h[1] + f[1] * 8, h[2] + a.dist]}
        base = os.path.splitext(a.out)[0]
        for name, cam in views.items():
            p = "%s_%s.png" % (base, name)
            c.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": {
                "location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, h), "projectionMode": "Perspective",
                "fOV": 45.0}, "mode": "Lit", "options": {"width": 400, "height": 400, "screenPercentage": 1.0}}, save_to=p)
            files.append(p)
    finally:
        os.remove(tmp)
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale 1"})
        c.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    cmd = ["magick", *files, "+append"]
    if a.label:
        cmd += ["-gravity", "north", "-background", "black", "-splice", "0x30", "-fill", "white", "-pointsize", "22",
                "-annotate", "+0+3", a.label]
    subprocess.run(cmd + [a.out], check=True)
    print("sheet", a.out)


if __name__ == "__main__":
    main()
