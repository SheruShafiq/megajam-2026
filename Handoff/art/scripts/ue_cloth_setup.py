# Editor Python (probe). ARGS: {"mesh": "/Game/Characters/ClydeV2/clydev2_ue/SkeletalMeshes/SK_ClydeV2",
#   "band_file": "D:/.../skirt_band.glb", "folder": "/Game/Cloth/ClydeV2", "cloth": "CA_CoatSkirt"}
# Steps before the cloth graph: the band (the skirt's pinned top) as a static mesh, a physics asset for the body (the cloth
# collides with it), a cloth asset made from the engine's "Skeletal Mesh Cloth" Dataflow template. Returns the paths and
# the template graph's structure. Written during the jam (2026-11-13).
import unreal

EAL = unreal.EditorAssetLibrary
out = {}
folder = ARGS["folder"]
mesh = unreal.load_asset(ARGS["mesh"])
# the band
t = unreal.AssetImportTask()
t.filename = ARGS["band_file"]
t.destination_path = folder + "/Band"
t.automated = True
t.replace_existing = True
t.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out["band"] = [str(d.package_name) for d in reg.get_assets_by_path(folder + "/Band", recursive=True)
               if str(d.asset_class_path.asset_name) == "StaticMesh"]
# the physics asset (capsules on the bones; the cloth collides with these)
sme = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
pa = mesh.get_editor_property("physics_asset")
if not pa:
    ok = sme.create_physics_asset(mesh, True) if hasattr(sme, "create_physics_asset") else False
    pa = mesh.get_editor_property("physics_asset")
out["physics_asset"] = pa.get_path_name() if pa else None
out["sections"] = sme.get_num_sections(mesh, 0)
# the cloth asset from the template
ss = unreal.get_editor_subsystem(unreal.DataflowScriptingSubsystem)
path = folder + "/" + ARGS["cloth"]
if EAL.does_asset_exist(path):
    EAL.delete_asset(path)
asset = ss.create_asset_with_dataflow(unreal.ChaosClothAsset.static_class(), path,
                                      "/ChaosClothAsset/DF_SkeletalMeshClothTemplate.DF_SkeletalMeshClothTemplate") \
    if True else None
out["cloth"] = asset.get_path_name() if asset else None
df = ss.get_dataflow_from_asset(asset)
out["dataflow"] = df.get_path_name() if df else None
out["graph"] = str(ss.get_graph_info(df, ""))
out
