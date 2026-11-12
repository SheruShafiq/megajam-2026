# Editor Python (probe project). ARGS: {"dark": true, "lamp": [x, y, z], "candela": 400}
# Switches the probe level between plain daylight and the film's look: the sun and sky off, the room dark,
# one warm point lamp (the bedside lamp's colour from make_sets.py, 1.0 0.76 0.46).
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith("PropStage_Lamp"):
        eas.destroy_actor(a)
dark = ARGS.get("dark", False)
for a in eas.get_all_level_actors():
    if isinstance(a, (unreal.DirectionalLight, unreal.SkyLight, unreal.SkyAtmosphere, unreal.ExponentialHeightFog)):
        a.set_is_temporarily_hidden_in_editor(dark)
        root = a.root_component
        for comp in a.get_components_by_class(unreal.SceneComponent):
            try:
                comp.set_visibility(not dark, True)
            except Exception:
                pass
out = {"dark": dark}
if dark:
    lamp = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*ARGS["lamp"]), unreal.Rotator(0, 0, 0))
    lamp.set_actor_label("PropStage_Lamp")
    c = lamp.get_component_by_class(unreal.PointLightComponent)
    c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    c.set_editor_property("intensity", ARGS.get("candela", 400.0))
    c.set_editor_property("light_color", unreal.Color(r=255, g=194, b=117, a=255))
    c.set_editor_property("attenuation_radius", 900.0)
    c.set_editor_property("source_radius", 12.0)
    out["lamp"] = lamp.get_path_name()
out
