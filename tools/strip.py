"""Motion strip: play in the editor, drive inputs, and grab stills fast enough to judge a move frame by frame.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.

Video recording needs the editor window on screen; this does not. The game is slowed (slomo), so
stills taken about every 0.1 s of real time land about 20 ms of game time apart at slomo 0.2.

  python tools/strip.py --out <folder> --name jump --shots 14 --slomo 0.2
      --inputs '[{"action": "/Game/Input/Actions/IA_Jump.IA_Jump", "value": [1, 0, 0], "at": 0.0, "hold": 0.3}]'

Each input is pressed `at` seconds of real time after the first still is requested and held for
`hold` seconds of real time. Writes <name>_NN.png and <name>_sheet.png (labels: game milliseconds
since the first still). Starts play mode if it is not running and stops it again unless --keep.
"""
import argparse
import base64
import json
import os
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sheet  # noqa: E402
import uemcp  # noqa: E402


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", required=True)
    parser.add_argument("--name", default="strip")
    parser.add_argument("--shots", type=int, default=12)
    parser.add_argument("--slomo", type=float, default=0.2)
    parser.add_argument("--slomo-command", default="slomo",
                        help="console command that sets game speed (a game that owns time dilation has its own, e.g. ac.TimeScale)")
    parser.add_argument("--console", action="append", default=[], help="console command to run before the first still (repeatable)")
    parser.add_argument("--inputs", default="[]", help="JSON list, or @file.json")
    parser.add_argument("--lead", type=float, default=0.0, help="real seconds to wait after pressing before the first still")
    parser.add_argument("--interval", type=float, default=0.0, help="real seconds to wait between stills (0: as fast as possible)")
    parser.add_argument("--resolution", type=int, default=960)
    parser.add_argument("--cols", type=int, default=6)
    parser.add_argument("--cell", type=int, default=320)
    parser.add_argument("--crop", help="left,top,right,bottom as fractions of the frame")
    parser.add_argument("--keep", action="store_true", help="leave play mode running")
    opts = parser.parse_args()
    inputs = uemcp.read_args(opts.inputs)
    os.makedirs(opts.out, exist_ok=True)

    client = uemcp.Client()
    started_here = not client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {})
    if started_here:
        client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "PIE")
    client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": f"{opts.slomo_command} {opts.slomo}"})
    for command in opts.console:
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})

    def press(entry):
        time.sleep(max(entry.get("at", 0.0), 0.0))
        value = entry.get("value", [1, 0, 0])
        uemcp.Client().tool("InputToolset.InputToolset.ApplyInput", {
            "entries": [{"action": {"refPath": entry["action"]}, "value": {"x": value[0], "y": value[1], "z": value[2]}}],
            "durationSeconds": entry.get("hold", 0.0)})

    threads = [threading.Thread(target=press, args=(entry,)) for entry in inputs]
    for thread in threads:
        thread.start()
    time.sleep(opts.lead)
    frames, game_times = [], []
    try:
        for shot in range(opts.shots):
            if shot and opts.interval > 0:
                time.sleep(opts.interval)
            result = client.request("tools/call", {"name": "call_tool", "arguments": {
                "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "CaptureGameViewport",
                "arguments": {"world": world, "maxResolution": opts.resolution}}})
            path = os.path.join(opts.out, f"{opts.name}_{shot:02d}.png")
            for block in result.get("content", []):
                if block.get("type") == "text":
                    game_times.append(json.loads(block["text"])["returnValue"]["metadata"]["worldTimeSeconds"])
                elif block.get("type") == "image":
                    with open(path, "wb") as handle:
                        handle.write(base64.b64decode(block["data"]))
                    frames.append(path)
    finally:
        for thread in threads:
            thread.join()
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": f"{opts.slomo_command} 1"})
        if started_here and not opts.keep:
            client.tool("EditorToolset.EditorAppToolset.StopPIE", {})

    labels = [f"{round((t - game_times[0]) * 1000)}ms" for t in game_times]
    crop = [float(v) for v in opts.crop.split(",")] if opts.crop else None
    out = sheet.build(frames, os.path.join(opts.out, f"{opts.name}_sheet.png"), opts.cols, opts.cell, labels, crop)
    gaps = [round((b - a) * 1000) for a, b in zip(game_times, game_times[1:])]
    print(f"{len(frames)} stills; game-time gaps (ms): {gaps}")
    print("sheet:", out)


if __name__ == "__main__":
    main()
