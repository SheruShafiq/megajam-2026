# Editor Python (probe). ARGS: {"cloth": "/Game/Cloth/ClydeV2/CA_CoatSkirt", "mesh": "<skeletal mesh path>",
#   "section": 1, "band": "<static mesh path>", "physics": "<physics asset path>", "max_distance_cm": 40}
# Turns the engine's "Skeletal Mesh Cloth" template graph into the coat skirt's cloth: both imports read the skirt's own
# section; the pinned band is not painted by hand but transferred: the band mesh (the skirt's top, its own static mesh)
# is imported, all its points selected, and that selection transferred by position onto the skirt ("Pin"); a weight map
# from it, 0 on the pin and 1 elsewhere, drives the max distance (0 cm: moves with the body; up to max_distance_cm:
# free), and the long-range tethers hang from the pinned points. Then the physics asset to collide with.
# Returns each step's result. Written during the jam (2026-11-13).
import unreal

ss = unreal.get_editor_subsystem(unreal.DataflowScriptingSubsystem)
asset = unreal.load_asset(ARGS["cloth"])
df = ss.get_dataflow_from_asset(asset)
out = {}


def ref(cls, path):
    p = path if "." in path.rsplit("/", 1)[-1] else path + "." + path.rsplit("/", 1)[-1]
    return "/Script/%s'%s'" % (cls, p)


def setp(node, props):
    try:
        ss.set_node_properties(df, node, props)
        out[node] = "ok"
    except Exception as e:
        out[node] = "ERR " + str(e)[:300]


def link(a, b):
    try:
        ss.add_link(df, a, b)
    except Exception as e:
        out["link %s -> %s" % (a, b)] = "ERR " + str(e)[:300]


SKM = ref("Engine.SkeletalMesh", ARGS["mesh"])
for n in ("SkeletalMesh_SIM", "SkeletalMesh_RENDER"):
    setp(n, {"SkeletalMesh": SKM})
for n in ("SkeletalMeshImport_SIM", "SkeletalMeshImport_RENDER"):
    setp(n, {"SkeletalMesh": SKM, "bImportSingleSection": "True", "SectionIndex": str(ARGS.get("section", 1))})
setp("SetPhysicsAsset", {"PhysicsAsset": ref("Engine.PhysicsAsset", ARGS["physics"])})
# the band: imported, every point selected as "Pin"
existing = [n for n in ("BandImport", "BandAll", "LowerImport", "BandMerge", "PinFromBand", "PinToMaxDistance")]
try:
    ss.remove_nodes(df, [n for n in existing if n in str(ss.get_graph_info(df, ""))])
except Exception:
    pass
ss.add_node(df, "", "FChaosClothAssetStaticMeshImportNode_v2", "BandImport", unreal.Vector2D(-200, 900))
setp("BandImport", {"StaticMesh": ref("Engine.StaticMesh", ARGS["band"])})
ss.add_node(df, "", "FChaosClothAssetProceduralSelectionNode", "BandAll", unreal.Vector2D(200, 900))
setp("BandAll", {"OutputName": "Pin", "Group": '(Name="SimVertices3D")', "SelectionType": "SelectAll"})
link("BandImport.Collection", "BandAll.Collection")
# the rest of the skirt, unselected, merged in: the reference the selection is transferred from
ss.add_node(df, "", "FChaosClothAssetStaticMeshImportNode_v2", "LowerImport", unreal.Vector2D(-200, 1100))
setp("LowerImport", {"StaticMesh": ref("Engine.StaticMesh", ARGS["lower"])})
ss.add_node(df, "", "FChaosClothAssetMergeClothCollectionsNode_v2", "BandMerge", unreal.Vector2D(400, 1000))
try:
    ss.add_node_pins(df, "BandMerge")
except Exception as e:
    out["add pins"] = "ERR " + str(e)[:200]
out["merge pins"] = [str(p.name) for p in ss.get_node_info(df, "BandMerge").pins]
link("BandAll.Collection", "BandMerge.Collections[0]")
link("LowerImport.Collection", "BandMerge.Collections[1]")
ss.add_node(df, "", "FChaosClothAssetSelectionNode_v2", "PinFromBand", unreal.Vector2D(600, 700))
setp("PinFromBand", {"OutputName": '(StringValue="Pin")', "InputName": '(StringValue="Pin")', "Group": '(Name="SimVertices3D")',
                     "SimTransferType": "Use3DSimMesh", "TransferSelectionThreshold": "0.5"})
link("MergeClothCollections.Collection", "PinFromBand.Collection")
link("BandMerge.Collection", "PinFromBand.TransferCollection")
try:
    ss.execute_node_function(df, "PinFromBand", "Transfer")
    out["transfer"] = "ok"
except Exception as e:
    out["transfer"] = "ERR " + str(e)[:300]
ss.add_node(df, "", "FChaosClothAssetSelectionToWeightMapNode", "PinToMaxDistance", unreal.Vector2D(1000, 700))
setp("PinToMaxDistance", {"WeightMapName": "MaxDistance", "SelectedValue": "0.0", "UnselectedValue": "1.0"})
link("PinFromBand.Collection", "PinToMaxDistance.Collection")
link("PinFromBand.OutputName.StringValue", "PinToMaxDistance.SelectionName")
link("PinToMaxDistance.Collection", "SimulationMaxDistanceConfig.Collection")
link("PinToMaxDistance.WeightMapName", "SimulationMaxDistanceConfig.MaxDistance.WeightMap")
try:
    ss.remove_nodes(df, ["WeightMap_MaxDistance"])
except Exception as e:
    out["remove WeightMap_MaxDistance"] = "ERR " + str(e)[:200]
setp("SimulationMaxDistanceConfig", {"MaxDistance": '(Low=0.000000,High=%f,WeightMap="MaxDistance")' % ARGS.get("max_distance_cm", 40)})
info = ss.get_node_info(df, "PinFromBand")
out["pin_indices"] = [str(p) for p in info.properties if "Indices" in str(p)][:1][0][:300] if info else None
unreal.EditorAssetLibrary.save_asset(ARGS["cloth"], only_if_is_dirty=False)
out
