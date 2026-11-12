"""The in-room sheet for a set built from generated pieces: import the fitted GLBs into the probe, stand them in a
stand-in room at their set places, photograph it in plain light and in the film's dark with the set's own lamps.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/props/scripts/room_sheet.py --set Kitchen
  python Handoff/props/scripts/room_sheet.py --set Court

Pieces come from Handoff/props/pieces.json (those with "set" equal to --set and a fitted file in generated/); a
"place" is [x, y, z] (turned by "yaw_in_set") or a list of [x, y, z, yaw]. Rooms, lamps, cameras and the scripted
context boxes are in ROOMS below, copied from AsCharged/Scripts/make_sets.py. Sheet:
Handoff/props/sheet/<set>_generated_in_room.png (top row plain, bottom row dark). Written during the jam (2026-11-12).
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

ROOMS = {
    "Kitchen": {"room": [860, 620, 290], "wall": "/Game/Look/MI_KitchenWall", "floor": "/Game/Look/MI_FloorWood", "open": [],
                "boxes": [["Rug", [40, 0, 1], [330, 230, 2], "/Game/Look/MI_Rug"],
                          ["Shelf", [-120, 298, 180], [360, 22, 5], "/Game/Look/MI_WoodDark"],
                          ["StoveGlow", [230, 252, 50], [50, 3, 22], "/Game/Look/MI_Glow_Warm"]],
                "lamps": [[40, 0, 186, 780.0, [1.0, 0.78, 0.48], 950.0], [230, 230, 110, 150.0, [1.0, 0.52, 0.22], 420.0],
                          [-150, -260, 170, 90.0, [0.4, 0.55, 1.0], 520.0]],
                "cams": [[(-400, -280, 175), (120, 120, 80), 75], [(-380, 260, 165), (300, -100, 90), 75], [(330, -270, 190), (-120, 150, 70), 75]]},
    "Court": {"room": [1800, 1400, 760], "wall": "/Game/Look/MI_Stone", "floor": "/Game/Look/MI_CourtFloor", "open": [],
              "work_cd": 400.0, "lamp_scale": 0.25,
              "boxes": [["Platform", [770, 0, 75], [260, 560, 150], "/Game/Look/MI_WoodDark"],
                        ["Runner", [215, 0, 0.8], [700, 150, 1.6], "/Game/Look/MI_Rug"]],
              "lamps": [[590, 190, 262, 160.0, [1.0, 0.76, 0.46], 600.0], [590, -190, 262, 160.0, [1.0, 0.76, 0.46], 600.0],
                        [-200, 0, 420, 260.0, [0.55, 0.65, 1.0], 1400.0], [-600, 0, 380, 160.0, [0.55, 0.65, 1.0], 1200.0]],
              "cams": [[(-860, -560, 330), (400, 100, 90), 70], [(-60, 520, 260), (-500, -150, 50), 70], [(-420, 0, 170), (600, 0, 170), 60]]},
}


def call(fn, *a, **k):
    for _ in range(60):
        try:
            return fn(*a, **k)
        except RuntimeError as e:
            if "slow task" in str(e) or "in flight" in str(e):
                time.sleep(10)
                continue
            raise


IMPORT = r'''
import unreal
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out = {}
for name, glb in ARGS["files"].items():
    folder = "/Game/Props/Gen/" + name
    found = [d for d in reg.get_assets_by_path(folder, recursive=True) if str(d.asset_class_path.asset_name) == "StaticMesh"]
    if not found or ARGS.get("reimport"):
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", glb)
        t.set_editor_property("destination_path", folder)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        found = [d for d in reg.get_assets_by_path(folder, recursive=True) if str(d.asset_class_path.asset_name) == "StaticMesh"]
    out[name] = str(found[0].package_name) if found else None
out
'''


def look(cam, target):
    d = [t - c for t, c in zip(target, cam)]
    return {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", required=True)
    ap.add_argument("--reimport", action="store_true")
    a = ap.parse_args()
    R = ROOMS[a.set]
    pieces = json.load(open(os.path.join(REPO, "Handoff", "props", "pieces.json"), encoding="utf-8-sig"))
    mine = {k: v for k, v in pieces.items() if isinstance(v, dict) and v.get("set") == a.set and
            os.path.exists(os.path.join(REPO, "Handoff", "props", "generated", "SM_%s.glb" % k))}
    c = uemcp.Client(timeout=900)
    tmp_py = os.path.join(HERE, "_import_tmp.py")
    open(tmp_py, "w", encoding="utf-8").write(IMPORT)
    try:
        paths = call(c.python, tmp_py, {"files": {k: os.path.join(REPO, "Handoff", "props", "generated", "SM_%s.glb" % k).replace("\\", "/")
                                                  for k in mine}, "reimport": a.reimport})
    finally:
        os.remove(tmp_py)
    props = []
    for k, v in mine.items():
        if not paths.get(k):
            print("no asset for", k)
            continue
        pl = v["place"]
        places = pl if isinstance(pl[0], list) else [pl + [v.get("yaw_in_set", 0) if isinstance(v.get("yaw_in_set", 0), (int, float)) else 0]]
        for p in places:
            props.append([paths[k], p[0], p[1], p[2], p[3]])
    O = [20000, 0, 0]
    worlds = call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    out = os.path.join(REPO, "Handoff", "props", "sheet")
    tmp = os.path.join(out, "_frames")
    os.makedirs(tmp, exist_ok=True)
    files = []
    # The probe's exposure is fixed for daylight, so both rows are lit by lamps with the sun off: a neutral work
    # light over the room (to see the pieces), then the set's own lamps scaled down by lamp_scale (to see the mood).
    sx, sy, hh = R["room"]
    work = [[x, y, hh - 20, R.get("work_cd", 60.0), [1.0, 0.97, 0.92], max(sx, sy) * 1.2] for x in (-sx / 4, sx / 4) for y in (-sy / 4, sy / 4)]
    for dark in (False, True):
        lamps = [[l[0], l[1], l[2], l[3] * R.get("lamp_scale", 0.05), l[4], l[5]] for l in R["lamps"]] if dark else work
        r = call(c.python, os.path.join(HERE, "ue_room2.py"), {"origin": O, "room": R["room"], "wall": R["wall"], "floor": R["floor"],
                                                                "open": R["open"], "props": props, "boxes": R["boxes"], "dark": True, "lamps": lamps})
        for i, (cam, tgt, fov) in enumerate(R["cams"]):
            cw = [O[j] + cam[j] for j in range(3)]
            tw = [O[j] + tgt[j] for j in range(3)]
            f = os.path.join(tmp, "%s_%s_%d.png" % (a.set, "dark" if dark else "plain", i))
            call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
                "world": world, "camera": {"location": {"x": cw[0], "y": cw[1], "z": cw[2]}, "rotation": look(cw, tw),
                                           "projectionMode": "Perspective", "fOV": fov},
                "mode": "Lit", "options": {"width": 640, "height": 400, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=f)
            files.append((f, "%s, view %d" % ("the set's own lamps at %g of their strength (the probe's exposure is fixed)" % R.get("lamp_scale", 0.05) if dark else "neutral work light", i + 1)))
    call(c.python, os.path.join(HERE, "ue_room2.py"), {"clear": True})
    sheet = os.path.join(out, "%s_generated_in_room.png" % a.set.lower())
    args = ["magick", "montage"]
    for f, label in files:
        args += ["-label", label, f]
    args += ["-tile", "%dx" % len(R["cams"]), "-geometry", "+2+2", "-pointsize", "15", "-background", "#222", "-fill", "white",
             "-title", "%s: generated pieces at their set places (%s)" % (a.set, ", ".join(sorted(mine))), sheet]
    subprocess.run(args, check=True)
    print("sheet", sheet, "pieces", sorted(mine), "placed", len(props))


if __name__ == "__main__":
    main()
