# Editor Python (probe). ARGS: {"origin": [x, y, z], "bodies": [{"label", "mesh", "at": [x, y], "yaw", "rim", "outline",
#   "held": {"glb_mesh": "/Game/Held/...", "bone": "hand_r", "loc": [..], "rot": [x,y,z,w]} | null}], "lamps": [[x,y,z,cd,[r,g,b],radius], ..],
#   "floor": "/Game/Look/MI_..", "dark": true}
# A small dark stage for the figures: a floor, the sun and sky off, the given lamps, each body with its rim material on
# every slot and its outline as the overlay material, and a held thing on a hand bone. Actors are labelled FigStage_*
# and replaced each run. Returns each body actor's path (for the per-frame animation settings) and each held actor's.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EAL = unreal.EditorAssetLibrary
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("FigStage_", "RoomStage_", "AnimStage_")):
        eas.destroy_actor(a)
O = ARGS.get("origin", [40000, 0, 0])


def at(p):
    return unreal.Vector(O[0] + p[0], O[1] + p[1], O[2] + p[2])


out = {"bodies": {}, "held": {}}
cube = EAL.load_asset("/Engine/BasicShapes/Cube")
floor = eas.spawn_actor_from_class(unreal.StaticMeshActor, at((0, 0, ARGS.get("floor_z", -5))))
floor.set_actor_label("FigStage_Floor")
floor.static_mesh_component.set_static_mesh(cube)
floor.set_actor_scale3d(unreal.Vector(12, 12, 0.1))
floor.static_mesh_component.set_material(0, EAL.load_asset(ARGS.get("floor", "/Game/Look/MI_FloorWood")))
dark = ARGS.get("dark", True)
for a in eas.get_all_level_actors():
    # The probe map is an open world: its landscape rises through the stage floor and buried the feet. Hide it too.
    if isinstance(a, (unreal.DirectionalLight, unreal.SkyLight, unreal.SkyAtmosphere, unreal.ExponentialHeightFog,
                      unreal.LandscapeStreamingProxy, unreal.WorldPartitionHLOD)):
        a.set_is_temporarily_hidden_in_editor(dark)
        for comp in a.get_components_by_class(unreal.SceneComponent):
            try:
                comp.set_visibility(not dark, True)
            except Exception:
                pass
for i, (x, y, z, cd, rgb, radius) in enumerate(ARGS.get("lamps", [])):
    lamp = eas.spawn_actor_from_class(unreal.PointLight, at((x, y, z)))
    lamp.set_actor_label("FigStage_Lamp_%d" % i)
    c = lamp.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    c.set_editor_property("intensity", cd)
    c.set_editor_property("light_color", unreal.Color(r=int(255 * rgb[0]), g=int(255 * rgb[1]), b=int(255 * rgb[2]), a=255))
    c.set_editor_property("attenuation_radius", radius)
    c.set_editor_property("source_radius", 15.0)
for b in ARGS["bodies"]:
    a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, at((b["at"][0], b["at"][1], 0)), unreal.Rotator(roll=0, pitch=0, yaw=b.get("yaw", 0)))
    a.set_actor_label("FigStage_" + b["label"])
    comp = a.skeletal_mesh_component
    comp.set_skeletal_mesh_asset(EAL.load_asset(b["mesh"]))
    rim = EAL.load_asset(b["rim"]) if b.get("rim") else None    # (dressed bodies carry their own per-slot rims)
    if rim:
        for s in range(len(comp.get_materials())):
            comp.set_material(s, rim)
    if b.get("outline"):
        comp.set_overlay_material(EAL.load_asset(b["outline"]))
    out["bodies"][b["label"]] = a.get_path_name()
    h = b.get("held")
    if h:
        sm = EAL.load_asset(h["mesh"])
        ha = eas.spawn_actor_from_class(unreal.StaticMeshActor, at((0, 0, 0)))
        ha.set_actor_label("FigStage_Held_" + b["label"])
        ha.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        ha.static_mesh_component.set_static_mesh(sm)
        ha.static_mesh_component.attach_to_component(comp, h["bone"], unreal.AttachmentRule.SNAP_TO_TARGET,
                                                     unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.KEEP_WORLD, False)
        ha.static_mesh_component.set_relative_location_and_rotation(unreal.Vector(*h["loc"]), unreal.Quat(*h["rot"]).rotator(), False, False)
        ha.static_mesh_component.set_visibility(bool(h.get("visible")), True)   # the film shows it per frame (hiding the actor in the editor overrode that); "visible": shown from the start (film_cloth.py plays the world)
        out["held"][b["label"]] = ha.get_path_name()
out
