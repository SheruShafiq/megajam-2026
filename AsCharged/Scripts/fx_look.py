"""Photograph an effect on the probe stage (fx_stage.py) during play, in a floating window of its own so no editor
panel covers it, and tile the frames into one sheet with their game times.

    UE_MCP_URL=http://127.0.0.1:18089/mcp python AsCharged/Scripts/fx_look.py --name fire [--shots 6] [--every 0.3]
        [--lead 3] [--slomo 1] [--console "..."] [--crop l,t,r,b]

Written during the jam (2026-11-13).
"""
import argparse
import base64
import json
import os
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import sheet  # noqa: E402
import uemcp  # noqa: E402

OUT = "D:/t/fxshots"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--shots", type=int, default=6)
    ap.add_argument("--every", type=float, default=0.3)
    ap.add_argument("--lead", type=float, default=3.0)
    ap.add_argument("--slomo", type=float, default=1.0)
    ap.add_argument("--console", action="append", default=[])
    ap.add_argument("--crop")
    ap.add_argument("--burst", help='JSON for fx_burst.py, fired once after the lead: {"system": ..., "at": [x,y,z], "yaw": 90}')
    ap.add_argument("--cols", type=int, default=3)
    ap.add_argument("--cell", type=int, default=640)
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    c = uemcp.Client()
    if c.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        c.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    c.tool("EditorToolset.EditorAppToolset.StartPIE", {"options": {"playMode": "PlayMode_InEditorFloating"}})
    try:
        world = next(w["world"] for w in c.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "PIE")
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "slomo %g" % a.slomo})
        for command in a.console:
            c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})
        time.sleep(a.lead)
        if a.burst:
            c.python(os.path.join(os.path.dirname(os.path.abspath(__file__)), "fx_burst.py"), json.loads(a.burst))
        frames, times = [], []
        for i in range(a.shots):
            if i:
                time.sleep(a.every)
            r = c.request("tools/call", {"name": "call_tool", "arguments": {
                "toolset_name": "SceneCaptureToolset.SceneCaptureToolset", "tool_name": "CaptureGameViewport",
                "arguments": {"world": world, "maxResolution": 1600}}})
            path = os.path.join(OUT, "%s_%02d.png" % (a.name, i))
            for block in r.get("content", []):
                if block.get("type") == "text":
                    times.append(json.loads(block["text"])["returnValue"]["metadata"]["worldTimeSeconds"])
                elif block.get("type") == "image":
                    with open(path, "wb") as h:
                        h.write(base64.b64decode(block["data"]))
                    frames.append(path)
    finally:
        c.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    labels = ["%dms" % round((t - times[0]) * 1000) for t in times]
    crop = [float(v) for v in a.crop.split(",")] if a.crop else None
    print(sheet.build(frames, os.path.join(OUT, a.name + "_sheet.png"), a.cols, a.cell, labels, crop))


if __name__ == "__main__":
    main()
