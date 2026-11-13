"""Close-ups of the judge's hands in play: the gavel fist and the page hand, at rest and through a strike.

    python AsCharged/Scripts/judge_hands.py [--beat 2] [--out devlog/look/judge_hands.png] [--strike-at 0.25,0.5]

Starts play in the editor, jumps to the court (ac.Beat), waits for the bench to settle, then takes offscreen stills
from cameras of its own round each hand (outside, from his eyes, from in front) and again during an ac.Strike.
Offscreen stills have no lighting history: they judge shape and placement, not the look. Written during the jam
(2026-11-13), when the judge got his own grip, curls and the indictment.
"""
import argparse
import math
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "Handoff", "anim", "scripts"))
import uemcp  # noqa: E402
from clip_film import patient  # noqa: E402

WHERE = r'''
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
out = {}
for a in unreal.GameplayStatics.get_all_actors_with_tag(w, ARGS.get("tag", "Judge")):
    m = a.get_component_by_class(unreal.SkeletalMeshComponent)
    for b in ("hand_r", "hand_l", "head", "middle_01_r", "middle_01_l"):
        v = m.get_socket_location(b)
        out[b] = [v.x, v.y, v.z]
    f = a.get_actor_forward_vector()
    out["forward"] = [f.x, f.y, f.z]
out
'''


def look(cam, tgt):
    d = [tgt[i] - cam[i] for i in range(3)]
    return {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--beat", default="2")
    ap.add_argument("--out", default=os.path.join(ROOT, "devlog", "look", "judge_hands.png"))
    ap.add_argument("--strike-at", default="0.3")
    ap.add_argument("--settle", type=float, default=6.0)
    ap.add_argument("--size", type=int, default=360)
    ap.add_argument("--tag", default="Judge", help="Judge (the court) or DreamJudge")
    a = ap.parse_args()
    c = uemcp.Client(timeout=300)
    tmp = os.path.join(os.environ.get("TEMP", HERE), "judge_where.py")
    open(tmp, "w", encoding="utf-8").write(WHERE)
    rows = []
    patient(c.tool, "EditorToolset.EditorAppToolset.StartPIE", {})
    try:
        time.sleep(4)
        patient(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.Beat " + a.beat})
        time.sleep(a.settle)
        world = next(w["world"] for w in patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] in ("PIE", "Game"))
        moments = [("rest", None)] + [("strike %.2fs" % float(t), float(t)) for t in a.strike_at.split(",") if t]
        for label, t in moments:
            if t is not None:
                patient(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.Strike"})
                time.sleep(t)
                patient(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "pause"})
            P = patient(c.python, tmp, {"tag": a.tag})
            f = P["forward"]
            right = [-f[1], f[0], 0.0]
            shots = []
            for hand in ("r", "l"):
                h = P["middle_01_" + hand]
                eye = P["head"]
                side = 1 if hand == "r" else -1
                cams = [("outside", [h[0] + right[0] * side * 34, h[1] + right[1] * side * 34, h[2] + 10]),
                        ("his eyes", [eye[0] - f[0] * 22 + right[0] * side * 16, eye[1] - f[1] * 22 + right[1] * side * 16, eye[2] + 34]),   # over his shoulder, clear of his head
                        ("in front", [h[0] + f[0] * 45, h[1] + f[1] * 45, h[2] + 14])]
                for name, cam in cams:
                    p = os.path.join(os.environ.get("TEMP", HERE), "jh_%s_%s_%s.png" % (label.split()[0], hand, name.replace(" ", "")))
                    patient(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": {
                        "location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, h), "projectionMode": "Perspective",
                        "fOV": 34.0 if name != "his eyes" else 50.0}, "mode": "Lit",
                        "options": {"width": a.size, "height": a.size, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=p)
                    subprocess.run(["magick", p, "-gravity", "NorthWest", "-fill", "white", "-pointsize", "16", "-annotate", "+6+4",
                                    "%s  %s hand  %s" % (label, "right" if hand == "r" else "left", name), p], check=True)
                    shots.append(p)
            row = os.path.join(os.environ.get("TEMP", HERE), "jh_row_%s.png" % label.split()[0])
            subprocess.run(["magick"] + shots + ["+append", row], check=True)
            rows.append(row)
            if t is not None:
                patient(c.tool, "ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "pause"})
    finally:
        patient(c.tool, "EditorToolset.EditorAppToolset.StopPIE", {})
        os.remove(tmp)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    subprocess.run(["magick"] + rows + ["-append", a.out], check=True)
    print("sheet:", a.out)


if __name__ == "__main__":
    main()
