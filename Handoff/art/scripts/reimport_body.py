"""Re-import one dressed body into the probe and give its slots the figure look (rim per slot, outline), then save.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/reimport_body.py WifeV2 D:/t/gen/wife_v2/wifev2_ue.glb [--hint humanoid]

The skeleton is kept, so clips already made for the body still play. Written during the jam (2026-11-13).
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
from prep_film import SAVE, call, uemcp  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("body")
ap.add_argument("glb")
ap.add_argument("--hint", default="humanoid")
a = ap.parse_args()
c = uemcp.Client(timeout=900)
r = call(c.tool, "EditorToolset.SkeletalMeshToolset.ImportFile",
         {"folderPath": "/Game/Characters/" + a.body, "assetName": "SK_" + a.body, "sourceFile": a.glb,
          "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
mesh = [x["refPath"].split(".")[0] for x in r if x["refPath"].split(".")[0].endswith("/SK_" + a.body)][0]
print("imported", mesh, flush=True)
print(call(c.python, os.path.join(HERE, "ue_figure_materials.py"), {"meshes": {a.body: mesh}, "body_tex_hint": {a.body: a.hint}}), flush=True)
tmp = os.path.join(os.environ.get("TEMP", HERE), "reimport_save_%d.py" % os.getpid())
open(tmp, "w", encoding="utf-8").write(SAVE)
try:
    print(call(c.python, tmp, {"folders": ["/Game/Characters/" + a.body, "/Game/Look/Figure"]}))
finally:
    os.remove(tmp)
