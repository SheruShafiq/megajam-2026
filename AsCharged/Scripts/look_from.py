"""Lit frames of a set from anywhere: play mode, a beat, then the beat's camera moved to each view and captured.

  python AsCharged/Scripts/look_from.py --beat 9 --wait 1.6 --camera Shot_CourtDock --origin 0,-9000,0 \
      --view back:500,300,450:-880,0,150:40 --view clerk:250,150,180:430,350,60:35 --out devlog/look/court_room.png

Each --view is name:eye x,y,z:target x,y,z:field of view, in the set's coordinates (origin added). The camera is the
shot actor the beat cut to, moved in the play world only (the level is not changed), so the frame is the game's own
picture with Lumen settled, unlike the offscreen capture. Written during the jam (2026-11-13).
"""
import argparse
import base64
import os
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import sheet  # noqa: E402
import uemcp  # noqa: E402

MOVE = '''
import unreal, math
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
cam = [a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.CameraActor) if a.get_actor_label() == CAMERA][0]
eye = unreal.Vector(*EYE)
d = unreal.Vector(*TARGET) - eye
yaw = math.degrees(math.atan2(d.y, d.x))
pitch = math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
cam.set_actor_location_and_rotation(eye, unreal.Rotator(roll=0, pitch=pitch, yaw=yaw), False, True)
cam.camera_component.set_field_of_view(FOV)
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--beat", type=int, required=True)
    parser.add_argument("--wait", type=float, default=2.0)
    parser.add_argument("--camera", required=True)
    parser.add_argument("--origin", default="0,0,0")
    parser.add_argument("--view", action="append", required=True)
    parser.add_argument("--settle", type=float, default=1.5, help="seconds after a move, for Lumen to catch up")
    parser.add_argument("--out", required=True)
    parser.add_argument("--resolution", type=int, default=1280)
    opts = parser.parse_args()
    origin = [float(v) for v in opts.origin.split(",")]

    client = uemcp.Client(timeout=120)

    def console(command):
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})

    if client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(2.0)
    world = next(w["world"] for w in client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "PIE")
    console("ac.Beat %d" % opts.beat)
    time.sleep(opts.wait)
    console("ac.TimeScale 0.01")   # hold the film (the engine's pause opens the game's pause menu)
    frames, labels = [], []
    shots_dir = os.path.join(os.path.dirname(os.path.abspath(opts.out)), "_frames")
    os.makedirs(shots_dir, exist_ok=True)
    for spec in opts.view:
        name, eye, target, fov = spec.split(":")
        eye = [float(v) + o for v, o in zip(eye.split(","), origin)]
        target = [float(v) + o for v, o in zip(target.split(","), origin)]
        script = "CAMERA = %r\nEYE = %r\nTARGET = %r\nFOV = %r\n" % (opts.camera, eye, target, float(fov)) + MOVE
        path = os.path.join(tempfile.gettempdir(), "ac_look_from.py")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(script)
        client.python(path, {})
        time.sleep(opts.settle)       # Lumen settles on the new view
        result = client.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "CaptureGameViewport",
            "arguments": {"world": world, "maxResolution": opts.resolution}}})
        out = os.path.join(shots_dir, name + ".png")
        for block in result.get("content", []):
            if block.get("type") == "image":
                with open(out, "wb") as handle:
                    handle.write(base64.b64decode(block["data"]))
                frames.append(out)
                labels.append(name)
    console("ac.TimeScale 1")
    client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    print("sheet:", sheet.build(frames, opts.out, 2, 800, labels, None))


if __name__ == "__main__":
    main()
