"""Import (or re-import) every generated model into the open editor and save it at once.

  python AsCharged/Scripts/import_assets.py [--only accused,wife,props]

One place that knows which file becomes which asset, so a lost editor session costs one command.
Bodies come from Rodin through Scripts/blender/prep_body.py; props from Scripts/blender/make_props.py.
Written during the jam (2026-11-12).
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

BODIES = {
    "accused": ("generated/rodin/20261112-060735_accused/accused_ue.glb", "/Game/Characters/Accused", "SK_Accused"),
    "wife": ("generated/rodin/20261112-063507_wife/wife_ue.glb", "/Game/Characters/Wife", "SK_Wife"),
    "brother": ("generated/rodin/20261112-071223_brother/brother_ue.glb", "/Game/Characters/Brother", "SK_Brother"),
    "faceless": ("generated/rodin/20261112-071431_faceless/faceless_ue.glb", "/Game/Characters/Faceless", "SK_Faceless"),
}
PROPS = ["Sword", "SheathedSword", "Pistol", "Gavel"]
# Generated with Rodin and fitted by the second session (Handoff/held): the same handle point and lengths as the
# box-built props above, which stay as the fallback. Import with --only held.
HELD = [("Pistol", "SM_HeldPistol"), ("Gavel", "SM_HeldGavel"), ("Knife_Reverse", "SM_HeldKnife"), ("Knife_Forward", "SM_HeldKnifeFwd"), ("Paper", "SM_HeldPaper")]   # Paper: the judge's indictment, modelled by script (make_paper.py)

SAVE = """
import unreal
saved = []
for folder in FOLDERS:
    if unreal.EditorAssetLibrary.does_directory_exist(folder):
        saved.append([folder, unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=False, recursive=True)])
saved
"""

STREET_TEXTURES = """
import unreal
tasks = []
for name, src in PICS:
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", "/Game/Street/Ground")
    task.set_editor_property("destination_name", "T_Street_" + name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
[list(t.get_editor_property("imported_object_paths")) for t in tasks]
"""


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--only", default="accused,wife,brother,faceless,props")
    parser.add_argument("--pieces", default="", help="furniture: only these manifest names (comma list); default all")
    opts = parser.parse_args()
    wanted = opts.only.split(",")
    client = uemcp.Client(timeout=600)
    folders = []
    for name, (source, folder, asset) in BODIES.items():
        if name not in wanted:
            continue
        result = client.tool("EditorToolset.SkeletalMeshToolset.ImportFile", {
            "folderPath": folder, "assetName": asset, "sourceFile": os.path.join(REPO, source).replace("\\", "/"),
            "bImportAnimations": False, "bCreatePhysicsAsset": False, "bReplaceExisting": True})
        print(name, "->", [r["refPath"].rsplit(".", 1)[-1] for r in result])
        folders.append(folder)
    if "props" in wanted:
        for prop in PROPS:
            result = client.tool("EditorToolset.StaticMeshToolset.ImportFile", {
                "folderPath": "/Game/Props", "assetName": "SM_" + prop,
                "sourceFile": os.path.join(REPO, "generated/blender/props", prop + ".glb").replace("\\", "/"),
                "bReplaceExisting": True})
            print(prop, "->", [r["refPath"].rsplit(".", 1)[-1] for r in result])
        folders.append("/Game/Props")
    if "held" in wanted:
        for prop, asset in HELD:
            result = client.tool("EditorToolset.StaticMeshToolset.ImportFile", {
                "folderPath": "/Game/Props/Held", "assetName": asset,
                "sourceFile": os.path.join(REPO, "Handoff/held/meshes", prop + ".glb").replace("\\", "/"),
                "bReplaceExisting": True})
            print("held", prop, "->", [r["refPath"] for r in result if "StaticMeshes" in r["refPath"]])
        folders.append("/Game/Props/Held")
    if "furniture" in wanted:
        # Generated furniture (Rodin), fitted by the second session to the footprint of the boxes it replaces:
        # every manifest under Handoff/props lists its pieces. make_sets.py places them where they exist.
        import glob
        import json
        for manifest in sorted(glob.glob(os.path.join(REPO, "Handoff", "props", "manifest_generated*.json"))):
            with open(manifest, "r", encoding="utf8") as handle:
                pieces = json.load(handle)
            for name, piece in pieces.items():
                if opts.pieces and name not in opts.pieces.split(","):
                    continue
                source = os.path.join(REPO, "Handoff", "props", piece["file"]).replace("\\", "/")
                if not os.path.exists(source):
                    print("furniture", name, "missing", source)
                    continue
                result = client.tool("EditorToolset.StaticMeshToolset.ImportFile", {
                    "folderPath": "/Game/Props/Set", "assetName": "SM_Set_" + name, "sourceFile": source, "bReplaceExisting": True})
                print("furniture", name, "->", [r["refPath"] for r in result if "StaticMeshes" in r["refPath"]])
        folders.append("/Game/Props/Set")
    if "house" in wanted:
        # the house's shell (claude-house, Handoff/house/INSTALL.md): 38 pieces, each placed by make_sets.py from house_placement.json
        import glob
        for source in sorted(glob.glob(os.path.join(REPO, "Handoff", "house", "glb", "SM_House_*.glb"))):
            name = os.path.splitext(os.path.basename(source))[0]
            if opts.pieces and name not in opts.pieces.split(","):
                continue
            result = client.tool("EditorToolset.StaticMeshToolset.ImportFile", {
                "folderPath": "/Game/Props/House", "assetName": name, "sourceFile": source.replace("\\", "/"), "bReplaceExisting": True})
            print("house", name, "->", [r["refPath"] for r in result if "StaticMeshes" in r["refPath"]])
        folders.append("/Game/Props/House")
    if "street" in wanted:
        # the street opening (claude-street2, Nov 15): every piece Handoff/street/street_layout.json places, fitted in
        # Blender by claude-street, into /Game/Street only; make_sets.py build_street_lane() places them
        import json
        layout = json.load(open(os.path.join(REPO, "Handoff", "street", "street_layout.json"), encoding="utf8"))
        for piece in sorted({e["piece"] for e in layout}):
            if opts.pieces and piece not in opts.pieces.split(","):
                continue
            source = os.path.join(REPO, "Handoff", "props", "generated", "SM_" + piece + ".glb").replace("\\", "/")
            result = client.tool("EditorToolset.StaticMeshToolset.ImportFile", {
                "folderPath": "/Game/Street", "assetName": "SM_" + piece, "sourceFile": source, "bReplaceExisting": True})
            print("street", piece, "->", [r["refPath"] for r in result if "StaticMeshes" in r["refPath"]])
        # the ground: three tiling pictures (fal, z-image tiling, Nov 14): road, paving, garden soil
        import glob
        pics = [(name, glob.glob(os.path.join(REPO, "generated", "fal", "street_" + name, "00_*.png"))[0].replace("\\", "/"))
                for name in ("asphalt", "paving", "garden")]
        code = os.path.join(os.environ.get("TEMP", "."), "ac_street_textures.py")
        with open(code, "w", encoding="utf-8") as handle:
            handle.write("PICS = " + repr(pics) + "\n" + STREET_TEXTURES)
        print("street ground:", client.python(code, {}))
        folders.append("/Game/Street")
    path = os.path.join(os.environ.get("TEMP", "."), "ac_save_folders.py")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("FOLDERS = " + repr(folders) + "\n" + SAVE)
    print("saved:", client.python(path, {}))


if __name__ == "__main__":
    main()
