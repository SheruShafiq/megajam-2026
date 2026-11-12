# Editor Python (probe project). ARGS: {"mesh": "/Game/Props/Furniture/SM_Bed"}
# What an imported prop looks like to the engine: bounds (cm) and where they sit around the pivot, material
# slot names, triangle count, and its simple collision (boxes, spheres, convex pieces).
import unreal

mesh = unreal.EditorAssetLibrary.load_asset(ARGS["mesh"])
b = mesh.get_bounding_box()
body = mesh.get_editor_property("body_setup")
agg = body.get_editor_property("agg_geom") if body else None
coll = {}
if agg:
    for kind in ("box_elems", "sphere_elems", "sphyl_elems", "convex_elems"):
        coll[kind] = len(agg.get_editor_property(kind))
sm = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
{"min": [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1)], "max": [round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)],
 "size": [round(b.max.x - b.min.x, 1), round(b.max.y - b.min.y, 1), round(b.max.z - b.min.z, 1)],
 "slots": [str(m.material_slot_name) for m in mesh.static_materials],
 "triangles": sm.get_number_verts(mesh, 0),
 "collision": coll, "collision_trace": str(body.get_editor_property("collision_trace_flag")) if body else None}

