# Editor Python (probe project). ARGS: {"meshes": [["/Game/...SM_Bed", x, y, yaw], ...]}
# Puts props on the photo stage (actors labelled PropStage_*), replacing the last ones. Returns their paths.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("PropStage_", "AnimStage_Body", "Duel_Wife", "Duel_Accused", "Duel_Sword")):
        eas.destroy_actor(a)
out = []
for i, (path, x, y, yaw) in enumerate(ARGS["meshes"]):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, 0), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_label("PropStage_%d" % i)
    a.static_mesh_component.set_static_mesh(unreal.EditorAssetLibrary.load_asset(path))
    out.append(a.get_path_name())
out
