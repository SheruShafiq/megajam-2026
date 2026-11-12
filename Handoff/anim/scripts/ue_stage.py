# Editor Python (probe project). ARGS: {"mesh": "/Game/...SK_Accused"}
# A bare photo stage: a floor at z=0, light, and one SkeletalMeshActor at the origin facing +Y.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("AnimStage_", "Duel_")):
        eas.destroy_actor(a)


def spawn(cls, label, loc=(0, 0, 0), rot=(0, 0, 0)):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]))
    a.set_actor_label("AnimStage_" + label)
    return a


floor = spawn(unreal.StaticMeshActor, "Floor", (0, 0, -5))
floor.static_mesh_component.set_static_mesh(unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube"))
floor.set_actor_scale3d(unreal.Vector(8, 8, 0.1))  # top face at z=0
grid = unreal.EditorAssetLibrary.load_asset("/Engine/EngineMaterials/WorldGridMaterial")
if grid:
    floor.static_mesh_component.set_material(0, grid)
if not [x for x in eas.get_all_level_actors() if isinstance(x, unreal.DirectionalLight)]:
    spawn(unreal.DirectionalLight, "Sun", (0, 0, 500), (0, -50, 30))
sky = spawn(unreal.SkyLight, "Sky", (0, 0, 300))
sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.light_component.set_intensity(1.5)
body = spawn(unreal.SkeletalMeshActor, "Body", (0, 0, 0), (0, 0, 0))   # yaw 90: the mesh's front (+Y in Unreal after import) faces the side camera's right
body.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.EditorAssetLibrary.load_asset(ARGS["mesh"]))
{"body": body.get_path_name()}



