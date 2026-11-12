"""Re-import corrected bodies over the existing skeletal meshes, the way AsCharged/Scripts/import_assets.py does,
then save only the meshes' folders and report what changed on disk.

  set UE_MCP_URL=http://127.0.0.1:<port>/mcp
  python Handoff/anim/scripts/reimport_bodies.py --content <Project>/Content --glb-dir D:/t/skin [--only accused,wife]

Same tool call and options as import_assets.py (bReplaceExisting, no animations, no physics asset).
Prints, per body, whether SK_<Body>_Skeleton.uasset is byte-identical afterwards (it must be, for the clips and
the pose libraries) and whether the mesh changed. Written during the jam (2026-11-12).
"""
import argparse
import time
import hashlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

BODIES = {"accused": "Accused", "wife": "Wife", "brother": "Brother", "faceless": "Faceless"}
SAVE = """
import unreal
out = []
for path in PATHS:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    out.append([path, unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False)])
out
"""


def digest(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()[:16]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--content", required=True)
    ap.add_argument("--glb-dir", required=True)
    ap.add_argument("--only", default="accused,wife,brother,faceless")
    ap.add_argument("--folder-save", action="store_true", help="save the whole body folder as AsCharged/Scripts/import_assets.py does")
    a = ap.parse_args()
    client = uemcp.Client(timeout=600)

    def call(fn, *args):
        for _ in range(60):   # the editor refuses tools while it runs a slow task (shader compiling); wait it out
            try:
                return fn(*args)
            except RuntimeError as e:
                if "slow task" not in str(e):
                    raise
                time.sleep(10)
        raise RuntimeError("editor stayed busy for 10 minutes")
    for key in a.only.split(","):
        body = BODIES[key]
        folder = "/Game/Characters/%s" % body
        rel = os.path.join("Characters", body, "%s_ue" % key, "SkeletalMeshes")
        skel_file = os.path.join(a.content, rel, "SK_%s_Skeleton.uasset" % body)
        mesh_file = os.path.join(a.content, rel, "SK_%s.uasset" % body)
        before = digest(skel_file), digest(mesh_file)
        result = call(client.tool, "EditorToolset.SkeletalMeshToolset.ImportFile", {
            "folderPath": folder, "assetName": "SK_" + body,
            "sourceFile": os.path.join(a.glb_dir, "%s_ue.glb" % key).replace("\\", "/"),
            "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
        made = [r["refPath"] for r in result]
        # Save only the mesh. A skeleton that the import left dirty would be saved by a folder save.
        mesh_path = "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (body, key, body)
        path = os.path.join(os.environ.get("TEMP", "."), "anim_save_mesh.py")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(("PATHS = " + repr([mesh_path]) + "\n" + SAVE) if not a.folder_save else ("import unreal\nunreal.EditorAssetLibrary.save_directory(" + repr(folder) + ", only_if_is_dirty=False, recursive=True)\n"))
        call(client.python, path, {})
        after = digest(skel_file), digest(mesh_file)
        print("%-9s import -> %s" % (key, [m.rsplit(".", 1)[-1] for m in made]))
        print("          skeleton byte-identical: %s   mesh changed: %s" % (before[0] == after[0], before[1] != after[1]))


if __name__ == "__main__":
    main()


