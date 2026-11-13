"""Follow one figure through a beat in play mode and print how its bones move: is it alive, does it jump, what does it do.

  python AsCharged/Scripts/figure_probe.py --beat 2 --actor Judge [--seconds 14] [--slomo 0.25] [--bones head,hand_r,...]

Samples the named actor's bones (world positions) about every 0.1 s of game time, slowed so the editor keeps up, and
prints per bone: how far it travels in all, the share of samples where it did not move (under 1 mm: a statue), and
the largest single step (a pop). Also prints a timeline of the hand and head heights so a strike or a nod can be read.
Written during the jam (2026-11-13), for the judge (the motion probe follows only the player and an enemy).
"""
import argparse
import json
import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

READ = r'''
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
out = {"t": unreal.GameplayStatics.get_time_seconds(w) if w else -1}
if w:
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Character):
        if ARGS["actor"].lower() in a.get_name().lower() or ARGS["actor"].lower() in a.get_actor_label().lower():
            m = a.get_component_by_class(unreal.SkeletalMeshComponent)
            out["name"] = a.get_name()
            out["mesh"] = m.get_skeletal_mesh_asset().get_name() if m and m.get_skeletal_mesh_asset() else None
            out["bones"] = {b: [round(c, 2) for c in (m.get_socket_location(b).x, m.get_socket_location(b).y, m.get_socket_location(b).z)] for b in ARGS["bones"]}
            out["dil"] = a.custom_time_dilation
            if ARGS.get("shot"):
                fwd = a.get_actor_forward_vector()
                loc = a.get_actor_location()
                cam = loc + fwd * ARGS["dist"] + unreal.Vector(0, 0, ARGS["up"])
                tgt = loc + unreal.Vector(0, 0, ARGS["aim"])
                out["cam"] = [cam.x, cam.y, cam.z, tgt.x, tgt.y, tgt.z]
            break
out
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--beat", type=int, required=True)
    ap.add_argument("--actor", required=True)
    ap.add_argument("--seconds", type=float, default=14)
    ap.add_argument("--slomo", type=float, default=0.25)
    ap.add_argument("--bones", default="head,neck_01,spine_03,hand_r,hand_l,lowerarm_r,pelvis")
    ap.add_argument("--out")
    ap.add_argument("--shots", help="folder: also photograph the figure from in front, every --every samples")
    ap.add_argument("--every", type=int, default=2)
    ap.add_argument("--dist", type=float, default=230)
    ap.add_argument("--up", type=float, default=40)
    ap.add_argument("--aim", type=float, default=30)
    a = ap.parse_args()
    bones = a.bones.split(",")
    c = uemcp.Client(timeout=300)
    tmp = os.path.join(os.environ.get("TEMP", HERE), "figure_probe_%d.py" % os.getpid())
    open(tmp, "w", encoding="utf-8").write(READ)
    c.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    rows = []
    try:
        for cmd in ("ac.Beat %d" % a.beat, "ac.AutoPlay 1", "ac.TimeScale %g" % a.slomo):
            c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": cmd})
        t0 = None
        while True:
            r = c.python(tmp, {"actor": a.actor, "bones": bones, "shot": bool(a.shots), "dist": a.dist, "up": a.up, "aim": a.aim})
            if "bones" not in r:
                time.sleep(0.2)
                continue
            t0 = r["t"] if t0 is None else t0
            r["t"] -= t0
            rows.append(r)
            if a.shots and "cam" in r and len(rows) % a.every == 0:
                os.makedirs(a.shots, exist_ok=True)
                cx, cy, cz, tx, ty, tz = r["cam"]
                d = (tx - cx, ty - cy, tz - cz)
                rot = {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0.0}
                world = next(w["world"] for w in c.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] in ("PIE", "Game"))
                c.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": {"location": {"x": cx, "y": cy, "z": cz},
                       "rotation": rot, "projectionMode": "Perspective", "fOV": 40.0}, "mode": "Lit",
                       "options": {"width": 480, "height": 480, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                       save_to=os.path.join(a.shots, "s_%04d_%05.2f.png" % (len(rows), r["t"])))
            if r["t"] > a.seconds:
                break
            time.sleep(0.4 * a.slomo / 0.25)
    finally:
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale 1"})
        c.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        os.remove(tmp)
    print("actor", rows[0].get("name"), "mesh", rows[0].get("mesh"), "samples", len(rows))
    for b in bones:
        steps = [math.dist(rows[i]["bones"][b], rows[i - 1]["bones"][b]) for i in range(1, len(rows))]
        still = sum(1 for s in steps if s < 0.1) / max(1, len(steps))
        print("%-11s travel %7.1f cm  still %3.0f%%  biggest step %6.1f cm" % (b, sum(steps), 100 * still, max(steps) if steps else 0))
    print("timeline (t, dil, head z, hand_r z, hand_r x/y):")
    for r in rows:
        h, hr = r["bones"].get("head"), r["bones"].get("hand_r")
        print("  %5.2f  %.1f  head %6.1f  hand_r %6.1f  (%7.1f, %7.1f)" % (r["t"], r.get("dil", 1), h[2] if h else 0, hr[2] if hr else 0, hr[0] if hr else 0, hr[1] if hr else 0))
    if a.out:
        json.dump(rows, open(a.out, "w"))


if __name__ == "__main__":
    main()
