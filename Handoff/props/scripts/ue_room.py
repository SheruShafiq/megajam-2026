# Editor Python (probe). ARGS: {"props": [[asset, x, y, z, yaw], ...], "room": [size_x, size_y, height], "paint": {...}}
# A stand-in bedroom: floor and three walls (the +Y wall left open for the camera), in the game's paints,
# with the props at their set places. Actors are labelled RoomStage_* and replaced each run.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("RoomStage_", "PropStage_", "AnimStage_", "Duel_")):
        eas.destroy_actor(a)
cube = eal.load_asset("/Engine/BasicShapes/Cube")


def slab(label, centre, size, mat):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*centre), unreal.Rotator(0, 0, 0))
    a.set_actor_label("RoomStage_" + label)
    a.static_mesh_component.set_static_mesh(cube)
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    a.static_mesh_component.set_material(0, eal.load_asset(mat))
    return a


sx, sy, h = ARGS["room"]
slab("Floor", (0, 0, -15), (sx + 60, sy + 60, 30), "/Game/Look/MI_FloorWood")
slab("Wall_PX", (sx / 2 + 15, 0, h / 2), (30, sy + 60, h), "/Game/Look/MI_BedroomWall")
slab("Wall_NX", (-sx / 2 - 15, 0, h / 2), (30, sy + 60, h), "/Game/Look/MI_BedroomWall")
slab("Wall_NY", (0, -sy / 2 - 15, h / 2), (sx + 60, 30, h), "/Game/Look/MI_BedroomWall")
slab("Rug", (20, 30, 1), (330, 210, 2), "/Game/Look/MI_Rug")
placed = []
for i, (path, x, y, z, yaw) in enumerate(ARGS["props"]):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_label("RoomStage_Prop_%d" % i)
    mesh = eal.load_asset(path)
    a.static_mesh_component.set_static_mesh(mesh)
    # A scripted prop's slots take the game's paints by name; a generated one keeps its own texture.
    for j, name in enumerate(a.static_mesh_component.get_material_slot_names()):
        mi = "/Game/Look/MI_%s" % name
        if eal.does_asset_exist(mi):
            a.static_mesh_component.set_material(j, eal.load_asset(mi))
    placed.append(path.rsplit("/", 1)[1])
placed
