# Editor Python (probe). ARGS: {"origin": [x, y, z], "room": [size_x, size_y, height], "wall": "/Game/Look/MI_..",
#   "floor": "/Game/Look/MI_..", "open": ["-X"], "props": [[asset, x, y, z, yaw], ...],
#   "boxes": [[label, [cx, cy, cz], [sx, sy, sz], "/Game/Look/MI_.."], ...], "dark": false,
#   "lamps": [[x, y, z, candela, [r, g, b], radius], ...]}
# A stand-in room for any set: floor and walls in the game's paints (a wall listed in "open" is left out), the
# generated props at their set places and turns, a few scripted boxes kept for context, and, when dark, the sun and
# sky off and the set's own lamps. Positions are in the set's own coordinates; the whole room stands at "origin",
# away from the probe's other stages. Actors are labelled RoomStage_* and replaced each run.
import unreal

eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("RoomStage_", "PropStage_")):
        eas.destroy_actor(a)
cube = eal.load_asset("/Engine/BasicShapes/Cube")
O = ARGS.get("origin", [20000, 0, 0])


def at(p):
    return unreal.Vector(O[0] + p[0], O[1] + p[1], O[2] + p[2])


def slab(label, centre, size, mat):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, at(centre), unreal.Rotator(0, 0, 0))
    a.set_actor_label("RoomStage_" + label)
    a.static_mesh_component.set_static_mesh(cube)
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    a.static_mesh_component.set_material(0, eal.load_asset(mat))
    return a


if ARGS.get("clear"):   # take the stand-in room down and put the daylight back
    ARGS = {"room": [0, 0, 0], "wall": None, "floor": None, "open": ["+X", "-X", "+Y", "-Y"], "props": [], "dark": False, "no_floor": True}
sx, sy, h = ARGS["room"]
opened = ARGS.get("open", [])
if not ARGS.get("no_floor"):
    slab("Floor", (0, 0, -15), (sx + 60, sy + 60, 30), ARGS["floor"])
for tag, centre, size in (("+X", (sx / 2 + 15, 0, h / 2), (30, sy + 60, h)), ("-X", (-sx / 2 - 15, 0, h / 2), (30, sy + 60, h)),
                          ("+Y", (0, sy / 2 + 15, h / 2), (sx + 60, 30, h)), ("-Y", (0, -sy / 2 - 15, h / 2), (sx + 60, 30, h))):
    if tag not in opened:
        slab("Wall" + tag, centre, size, ARGS["wall"])
for label, centre, size, mat in ARGS.get("boxes", []):
    slab("Box_" + label, centre, size, mat)
placed = []
for i, (path, x, y, z, yaw) in enumerate(ARGS["props"]):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, at((x, y, z)), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_label("RoomStage_Prop_%d" % i)
    a.static_mesh_component.set_static_mesh(eal.load_asset(path))
    placed.append(path.rsplit("/", 1)[1])
dark = ARGS.get("dark", False)
for a in eas.get_all_level_actors():
    if isinstance(a, (unreal.DirectionalLight, unreal.SkyLight, unreal.SkyAtmosphere, unreal.ExponentialHeightFog)):
        a.set_is_temporarily_hidden_in_editor(dark)
        for comp in a.get_components_by_class(unreal.SceneComponent):
            try:
                comp.set_visibility(not dark, True)
            except Exception:
                pass
if "exposure" in ARGS:   # a fixed exposure (EV100), so the probe's auto exposure does not wash a dark room to white
    ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, at((0, 0, 100)), unreal.Rotator(0, 0, 0))
    ppv.set_actor_label("RoomStage_Exposure")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_method", True)
    s.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    s.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    s.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    s.set_editor_property("override_auto_exposure_bias", True)
    s.set_editor_property("auto_exposure_bias", float(ARGS["exposure"]))
    ppv.set_editor_property("settings", s)
if dark:
    for i, (x, y, z, cd, rgb, radius) in enumerate(ARGS.get("lamps", [])):
        lamp = eas.spawn_actor_from_class(unreal.PointLight, at((x, y, z)), unreal.Rotator(0, 0, 0))
        lamp.set_actor_label("RoomStage_Lamp_%d" % i)
        c = lamp.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        c.set_editor_property("intensity", cd)
        c.set_editor_property("light_color", unreal.Color(r=int(255 * rgb[0]), g=int(255 * rgb[1]), b=int(255 * rgb[2]), a=255))
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("source_radius", 10.0)
{"placed": placed, "dark": dark}
