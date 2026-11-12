# Editor Python (probe). ARGS: {"mesh": "/Game/Characters/Accused/.../SK_Accused", "anim": "/Game/Anim/Accused/A_Look_Aim_Pistol",
#   "time": 0.0, "items": [{"glb": "D:/.../Pistol.glb", "name": "Pistol", "bone": "hand_r", "rot": [x,y,z,w], "loc": [x,y,z]}]}
# Stages the body (ue_stage.py's labels: AnimStage_), poses it on one frame of the clip, imports each held model once
# (/Game/Held/<name>) and attaches it to the bone with the grip transform the game uses (AACFighter::MakeItem:
# relative to the hand bone). Returns the hand bones' world positions so the caller can aim close-up cameras.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
reg = unreal.AssetRegistryHelpers.get_asset_registry()
body = None
for a in eas.get_all_level_actors():
    if a.get_actor_label() == "AnimStage_Body":
        body = a
    elif a.get_actor_label().startswith(("AnimStage_Held", "AnimStage_HeldLamp")):
        eas.destroy_actor(a)
comp = body.skeletal_mesh_component
comp.set_skeletal_mesh_asset(unreal.EditorAssetLibrary.load_asset(ARGS["mesh"]))
anim = unreal.EditorAssetLibrary.load_asset(ARGS["anim"])
# the pose itself is set by the caller through ObjectToolset.SetProperties (AnimationData), as shoot.py does


def held_mesh(glb, name):
    folder = "/Game/Held/" + name
    found = [d for d in reg.get_assets_by_path(folder, recursive=True) if str(d.asset_class_path.asset_name) == "StaticMesh"]
    if not found or ARGS.get("reimport"):
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", glb)
        t.set_editor_property("destination_path", folder)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        found = [d for d in reg.get_assets_by_path(folder, recursive=True) if str(d.asset_class_path.asset_name) == "StaticMesh"]
    return unreal.EditorAssetLibrary.load_asset(str(found[0].package_name))


made = []
for it in ARGS.get("items", []):
    sm = held_mesh(it["glb"], it["name"])
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
    a.set_actor_label("AnimStage_Held_" + it["name"] + "_" + it["bone"])
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    a.static_mesh_component.set_static_mesh(sm)
    a.static_mesh_component.attach_to_component(comp, it["bone"], unreal.AttachmentRule.SNAP_TO_TARGET,
                                                unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.KEEP_WORLD, False)
    q = unreal.Quat(*it["rot"])
    a.static_mesh_component.set_relative_location_and_rotation(unreal.Vector(*it["loc"]), q.rotator(), False, False)
    made.append(sm.get_path_name())

pose0 = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, ARGS.get("time", 0.0), unreal.AnimPoseEvaluationOptions())
hv = unreal.AnimPoseExtensions.get_bone_pose(pose0, ARGS.get("light_bone", "hand_r"), unreal.AnimPoseSpaces.WORLD).translation
for i, off in enumerate(((-60, 40, 50), (40, 70, 20))):   # a key light from the side above, a fill from the front
    lamp = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(hv.x + off[0], hv.y + off[1], hv.z + off[2]))
    lamp.set_actor_label("AnimStage_HeldLamp%d" % i)
    lamp.point_light_component.set_intensity(ARGS.get("lamp", 6.0) * (1.0 if i == 0 else 0.4))
    lamp.point_light_component.set_attenuation_radius(400.0)
    lamp.point_light_component.set_cast_shadows(i == 0)
pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, ARGS.get("time", 0.0), unreal.AnimPoseEvaluationOptions())
out = {"held": made, "actor": body.get_path_name()}
for b in ("hand_r", "hand_l", "head"):
    v = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD).translation
    out[b] = [v.x, v.y, v.z]
out
