"""Photograph a body in motion from a camera of the test's own, not the player's.

    python AsCharged/Scripts/watch.py --out <folder> --name walk [--who player|enemy] [--side 90] [--far 430]
        [--shots 12] [--slomo 0.2] [--console "ac.Beat 0"] [--inputs @file.json] [--lead 1.0]

The game camera belongs to the player and sits behind him, which is the worst place to judge a walk or a blow
from. This starts (or joins) play in the editor, slows the game, and takes stills offscreen from a camera that
stands to one side of the body and follows it: --side is the angle round the body from its front (90: its right
side, 0: face on, 180: from behind), --far the distance in cm. Offscreen stills have no lighting history, so
they are for judging motion and silhouette, never the look. Writes <name>_NN.png and <name>_sheet.png.
Written during the jam (2026-11-12), when the animation was rebuilt.
"""
import argparse
import base64
import json
import math
import os
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import sheet  # noqa: E402
import uemcp  # noqa: E402

WHERE = """
import json
import unreal
world = unreal.UnrealEditorSubsystem().get_game_world()
out = {}
pawn = unreal.GameplayStatics.get_player_pawn(world, 0)
here = pawn.get_actor_location() if pawn else unreal.Vector(0, 0, 0)
if pawn:
    out["player"] = [here.x, here.y, here.z, pawn.get_actor_rotation().yaw]
best, nearest = None, 1e12
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.load_class(None, "/Script/AsCharged.ACEnemy")):
    if actor.get_editor_property("hidden"):
        continue
    at = actor.get_actor_location()
    for tag in actor.tags:   # --who <tag>: a body by its tag (Brother, Wife), not the nearest
        out[str(tag)] = [at.x, at.y, at.z, actor.get_actor_rotation().yaw]
    gap = (at.x - here.x) ** 2 + (at.y - here.y) ** 2
    if gap < nearest:   # the one he is fighting: every set has bodies standing by in it
        best, nearest = [at.x, at.y, at.z, actor.get_actor_rotation().yaw], gap
out["enemy"] = best
out["time"] = unreal.GameplayStatics.get_time_seconds(world)
json.dumps(out)
"""


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", required=True)
    parser.add_argument("--name", default="watch")
    parser.add_argument("--who", default="player")
    parser.add_argument("--side", type=float, default=90.0)
    parser.add_argument("--far", type=float, default=430.0)
    parser.add_argument("--lens", type=float, default=30.0)
    parser.add_argument("--shots", type=int, default=12)
    parser.add_argument("--slomo", type=float, default=0.2)
    parser.add_argument("--console", action="append", default=[])
    parser.add_argument("--pre", action="append", default=[], help="console command run before play starts (repeatable)")
    parser.add_argument("--inputs")
    parser.add_argument("--lead", type=float, default=1.0)
    parser.add_argument("--settle", type=float, default=0.0, help="real seconds to wait after the console commands, at full speed")
    parser.add_argument("--cols", type=int, default=6)
    parser.add_argument("--cell", type=int, default=320)
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--up", type=float, default=0.0, help="raise the camera by this many cm (hands at the face)")
    opts = parser.parse_args()
    os.makedirs(opts.out, exist_ok=True)
    where_file = os.path.join(opts.out, "_where.py")
    with open(where_file, "w", encoding="utf8") as handle:
        handle.write(WHERE)

    client = uemcp.Client()
    started_here = not client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {})
    if started_here:
        for command in opts.pre:   # switches read when play starts (ac.VeeKimodo, ac.OldBodies)
            client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})
        client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
        time.sleep(1.5)
    world = next(w["world"] for w in client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "PIE")
    for command in opts.console:
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})
    if opts.settle > 0:
        time.sleep(opts.settle)
    client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale %s" % opts.slomo})

    def press(entry):
        time.sleep(max(entry.get("at", 0.0), 0.0))
        value = entry.get("value", [1, 0, 0])
        uemcp.Client().tool("InputToolset.InputToolset.ApplyInput", {
            "entries": [{"action": {"refPath": entry["action"]}, "value": {"x": value[0], "y": value[1], "z": value[2]}}],
            "durationSeconds": entry.get("hold", 0.0)})

    threads = [threading.Thread(target=press, args=(entry,)) for entry in (uemcp.read_args(opts.inputs) if opts.inputs else [])]
    for thread in threads:
        thread.start()
    time.sleep(opts.lead)
    frames, labels, first = [], [], None
    try:
        for shot in range(opts.shots):
            spot = client.python(where_file)
            spot = spot if isinstance(spot, dict) else json.loads(spot)
            body = spot.get(opts.who)
            if not body:
                raise SystemExit("no %s in the play world" % opts.who)
            first = spot["time"] if first is None else first
            x, y, z, yaw = body
            angle = math.radians(yaw + opts.side)
            cam = (x + opts.far * math.cos(angle), y + opts.far * math.sin(angle), z + 10.0 + opts.up)
            look = math.degrees(math.atan2(y - cam[1], x - cam[0]))
            result = client.request("tools/call", {"name": "call_tool", "arguments": {
                "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "Capture",
                "arguments": {"world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]},
                                                         "rotation": {"pitch": -2.0, "yaw": look, "roll": 0.0}, "fOV": opts.lens},
                              "mode": "Lit", "options": {"width": 640, "height": 640}}}})
            path = os.path.join(opts.out, "%s_%02d.png" % (opts.name, shot))
            for block in result.get("content", []):
                if block.get("type") == "image":
                    with open(path, "wb") as handle:
                        handle.write(base64.b64decode(block["data"]))
                    frames.append(path)
                    labels.append("%dms" % round((spot["time"] - first) * 1000))
                elif block.get("type") == "text" and not frames:
                    print(block["text"][:300])
    finally:
        for thread in threads:
            thread.join()
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale 1"})
        if started_here and not opts.keep:
            client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        os.remove(where_file)
    if frames:
        print("sheet:", sheet.build(frames, os.path.join(opts.out, opts.name + "_sheet.png"), opts.cols, opts.cell, labels, None))
    print(len(frames), "stills")


if __name__ == "__main__":
    main()
