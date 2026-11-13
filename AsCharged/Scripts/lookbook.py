"""Look book: one frame from each key shot of the film, tiled into a single sheet.

  python AsCharged/Scripts/lookbook.py [--out devlog/look/lookbook.png] [--only court_wide,dream]

It starts play mode, jumps the film from beat to beat with the ac.Beat switch, waits for the shot
to settle, and captures the game's own picture (film bars, cards and all). The look pass is judged
on this sheet: every change to light or colour is seen across the whole film at once.
Written during the jam (2026-11-12).
"""
import argparse
import base64
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import sheet  # noqa: E402
import uemcp  # noqa: E402

# name, beat number (see EACBeat), seconds to wait, extra console commands
SHOTS = [
    ("menu", 1, 4.0, []),
    ("court_wide", 2, 2.6, []),
    ("court_wide_cut", 2, 8.5, []),
    ("count_one", 3, 2.4, []),
    ("fragment_wife", 4, 2.0, []),
    ("fragment_brother", 6, 2.0, []),
    ("fragment_house", 8, 2.0, []),
    ("court_dock", 9, 1.6, []),
    ("home", 10, 2.5, []),
    ("duel_frame", 11, 5.6, ["ac.AutoParry 0.1"]),
    ("brother_enters", 12, 1.2, []),
    ("bullets", 13, 4.4, ["ac.AutoParry 0.1"]),
    ("the_draw", 14, 0.9, []),
    ("roof", 17, 1.4, []),
    ("last_charge", 21, 1.6, []),
    ("verdict", 22, 1.6, []),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", default=os.path.join(REPO, "devlog", "look", "lookbook.png"))
    parser.add_argument("--only")
    parser.add_argument("--resolution", type=int, default=1280)
    parser.add_argument("--cols", type=int, default=4)
    parser.add_argument("--cell", type=int, default=640)
    parser.add_argument("--keep", action="store_true", help="leave play mode running")
    opts = parser.parse_args()
    wanted = opts.only.split(",") if opts.only else [s[0] for s in SHOTS]

    client = uemcp.Client(timeout=120)

    def console(command):
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})

    if client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(2.0)
    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "PIE")
    shots_dir = os.path.join(os.path.dirname(opts.out), "_frames")
    os.makedirs(shots_dir, exist_ok=True)
    frames, labels = [], []
    for name, beat, wait, extra in SHOTS:
        if name not in wanted:
            continue
        console("ac.AutoParry -1")
        for command in extra:
            console(command)
        console("ac.Beat 1")          # leave the beat first, so asking for the same beat twice still restarts it
        console(f"ac.Beat {beat}")
        time.sleep(wait)
        result = client.request("tools/call", {"name": "call_tool", "arguments": {
            "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "CaptureGameViewport",
            "arguments": {"world": world, "maxResolution": opts.resolution}}})
        path = os.path.join(shots_dir, name + ".png")
        for block in result.get("content", []):
            if block.get("type") == "image":
                with open(path, "wb") as handle:
                    handle.write(base64.b64decode(block["data"]))
                frames.append(path)
                labels.append(name)
    if not opts.keep:
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    print("sheet:", sheet.build(frames, opts.out, opts.cols, opts.cell, labels, None))


if __name__ == "__main__":
    main()
