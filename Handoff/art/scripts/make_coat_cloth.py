"""The whole coat-cloth recipe for one body in the probe, in order: split the skirt (Blender), re-import the body with
the skirt as section 1, import the band and lower meshes, make the physics asset and the cloth asset, build its graph,
refresh it, create the clothing and bind it to LOD 0 section 1.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/make_coat_cloth.py --body JudgeV2 --rigged D:/t/gen/judge/Judge_ue.glb --cut 0.95
      [--band 0.06] [--max-distance 40]

The body must already be in the probe (prep_bodies.py) so its clips exist. Written during the jam (2026-11-13).
"""
import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
from prep_film import call, uemcp  # noqa: E402

BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe"
REFRESH = r'''
import unreal
ss = unreal.get_editor_subsystem(unreal.DataflowScriptingSubsystem)
a = unreal.load_asset(ARGS["cloth"])
ss.execute_node_function(ss.get_dataflow_from_asset(a), "ClothAssetTerminal", "Refresh")
unreal.EditorAssetLibrary.save_asset(ARGS["cloth"], only_if_is_dirty=False)
"refreshed"
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--body", required=True)
    ap.add_argument("--rigged", required=True)
    ap.add_argument("--cut", type=float, default=0.95)
    ap.add_argument("--band", type=float, default=0.06)
    ap.add_argument("--max-distance", type=float, default=40)
    a = ap.parse_args()
    B, low = a.body, a.body.lower()
    work = os.path.dirname(os.path.abspath(a.rigged))
    split = os.path.join(work, "%s_cloth_ue.glb" % low)
    band = os.path.join(work, "%s_band.glb" % low)
    subprocess.run([BLENDER, "--background", "--python", os.path.join(REPO, "Handoff", "anim", "scripts", "split_skirt.py"), "--",
                    a.rigged, split, band, "--cut", str(a.cut), "--band", str(a.band)], check=True, capture_output=True)
    named = os.path.join(work, "%s_ue.glb" % low)            # the file name becomes the import's folder name
    shutil.copyfile(split, named)
    subprocess.run([sys.executable, os.path.join(HERE, "reimport_body.py"), B, named.replace("\\", "/")], check=True)
    c = uemcp.Client(timeout=900)
    mesh = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (B, low, B)
    folder = "/Game/Cloth/" + B
    for f, sub in ((band, "Band"), (band.replace(".glb", "_lower.glb"), "Lower")):
        print(call(c.python, os.path.join(HERE, "ue_import_held.py"), {"file": f.replace("\\", "/"), "folder": folder + "/" + sub}))
    r = call(c.python, os.path.join(HERE, "ue_cloth_setup.py"), {"mesh": mesh, "band_file": band.replace("\\", "/"), "folder": folder, "cloth": "CA_CoatSkirt"})
    print("setup", r.get("cloth"), r.get("physics_asset"), "sections", r.get("sections"))
    bname = os.path.splitext(os.path.basename(band))[0]
    r = call(c.python, os.path.join(HERE, "ue_cloth_graph.py"), {
        "cloth": folder + "/CA_CoatSkirt", "mesh": mesh, "section": 1,
        "band": "%s/Band/%s/StaticMeshes/%s" % (folder, bname, bname),
        "lower": "%s/Lower/%s_lower/StaticMeshes/%s_lower" % (folder, bname, bname),
        "physics": r.get("physics_asset", "").split(".")[0], "max_distance_cm": a.max_distance})
    print("graph", {k: v for k, v in r.items() if str(v).startswith("ERR") and "WeightMap_MaxDistance" not in k}, str(r.get("pin_indices"))[:80])
    tmp = os.path.join(os.environ.get("TEMP", HERE), "mcc_refresh_%d.py" % os.getpid())
    open(tmp, "w", encoding="utf-8").write(REFRESH)
    try:
        print(call(c.python, tmp, {"cloth": folder + "/CA_CoatSkirt"}))
    finally:
        os.remove(tmp)
    T = "ChaosClothAssetToolset.ChaosClothAssetToolset"
    print(call(c.tool, T + ".CreateClothingAsset", {"skeletalMeshPath": mesh + ".SK_" + B, "chaosClothAssetPath": folder + "/CA_CoatSkirt.CA_CoatSkirt"}))
    print(call(c.tool, T + ".AssignClothingToSection", {"skeletalMeshPath": mesh + ".SK_" + B, "clothingAssetName": "CA_CoatSkirt",
                                                        "lodIndex": 0, "sectionIndex": 1, "clothingLodIndex": 0}))
    print("CLOTH done", B)


if __name__ == "__main__":
    main()
