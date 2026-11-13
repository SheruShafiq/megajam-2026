"""Runs inside a probe editor (not the game's): a small night stage to judge the effects on, lit and exposed like
the game (fixed exposure 5, the game's bloom, grain, vignette, contrast and saturation from make_sets.py).

    UE_MCP_URL=http://127.0.0.1:18089/mcp python tools/uemcp.py py AsCharged/Scripts/fx_stage.py

A pale plaster wall 3 m behind the effect, a dark wooden floor, a figure-sized column 1.8 m tall for scale, a
moonlight from the side, a player start 6 m in front looking at the effect's foot. The fire stands at the origin
with the game's own two lamps (AACFire: one for the figures, one for the place). Written during the jam (2026-11-13).
"""
import unreal

# ARGS {"mode": "fire"} (default: the fire's lamp on) or {"mode": "duel"} (a moonlit room, as the bedroom fights)
MODE = (globals().get("ARGS") or {}).get("mode", "fire")

eal = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

MAP = "/Game/L_FxStage"
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if world and world.get_path_name().startswith(MAP):
    pass   # already open (it may have unsaved changes: it is rebuilt below anyway)
elif eal.does_asset_exist(MAP):
    levels.load_level(MAP)
else:
    levels.new_level(MAP)
for a in actors.get_all_level_actors():
    if a.get_actor_label().startswith("Fx_"):
        actors.destroy_actor(a)

CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
CYL = eal.load_asset("/Engine/BasicShapes/Cylinder")
BASE = eal.load_asset("/Engine/BasicShapes/BasicShapeMaterial")


def tint(name, rgb, rough):
    path = "/Game/Stage/" + name
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, "/Game/Stage", unreal.Material, unreal.MaterialFactoryNew())
    mel = unreal.MaterialEditingLibrary
    c = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    r = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    r.set_editor_property("r", rough)
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


def box(label, mesh, at, size, mat):
    a = actors.spawn_actor_from_object(mesh, unreal.Vector(*at), unreal.Rotator(0, 0, 0))
    a.set_actor_label("Fx_" + label)
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    a.static_mesh_component.set_material(0, mat)
    return a


plaster = tint("M_Plaster", (0.55, 0.50, 0.44), 0.9)
wood = tint("M_Wood", (0.09, 0.06, 0.045), 0.7)
cloth = tint("M_Figure", (0.05, 0.05, 0.06), 0.8)
box("Floor", CUBE, (0, 0, -5), (3000, 3000, 10), wood)
box("Wall", CUBE, (300, 0, 300), (20, 1600, 600), plaster)
box("Scale", CYL, (-120, 170, 90), (45, 45, 180), cloth)

moon = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(0, -35, 120))
moon.set_actor_label("Fx_Moon")
mc = moon.light_component
mc.set_editor_property("intensity", 0.08 if MODE == "fire" else 4.0)
mc.set_light_color(unreal.LinearColor(0.55, 0.65, 1.0, 1.0))

sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500), unreal.Rotator(0, 0, 0))
sky.set_actor_label("Fx_Sky")
sc = sky.get_component_by_class(unreal.SkyLightComponent)
sc.set_editor_property("intensity", 0.03)
sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sc.set_editor_property("lower_hemisphere_color", unreal.LinearColor(0.02, 0.02, 0.03, 1))


def lamp(label, at, candela, radius):
    l = actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*at), unreal.Rotator(0, 0, 0))
    l.set_actor_label("Fx_" + label)
    c = l.point_light_component
    c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    c.set_editor_property("intensity", candela)
    c.set_light_color(unreal.LinearColor(1.0, 0.5, 0.18, 1.0))
    c.set_editor_property("attenuation_radius", radius)
    c.set_editor_property("source_radius", 40.0)
    return l


if MODE == "fire":
    lamp("FireLamp", (-60, 0, 110), 1900.0, 1200.0)
else:
    fill = lamp("Fill", (-450, -300, 260), 220.0, 2500.0)   # a cool lamp off to one side: the room is just visible
    fill.point_light_component.set_light_color(unreal.LinearColor(0.45, 0.55, 1.0, 1.0))   # the place, from two metres off the wall (AACFire)

ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
ppv.set_actor_label("Fx_Look")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")


def setting(name, value):
    s.set_editor_property("override_" + name, True)
    s.set_editor_property(name, value)


setting("auto_exposure_min_brightness", 5.0)
setting("auto_exposure_max_brightness", 5.0)
setting("motion_blur_amount", 0.0)
setting("film_grain_intensity", 0.32)
setting("vignette_intensity", 0.62)
setting("bloom_intensity", 0.85)
setting("color_contrast", unreal.Vector4(1.07, 1.07, 1.07, 1.0))
setting("color_saturation", unreal.Vector4(0.90, 0.90, 0.90, 1.0))
ppv.set_editor_property("settings", s)

fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
fog.set_actor_label("Fx_Air")
fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fc.set_editor_property("fog_density", 0.02)
fc.set_editor_property("fog_height_falloff", 0.001)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0, 0, 0, 1))
fc.set_editor_property("enable_volumetric_fog", True)

start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-600, 0, 70), unreal.Rotator(0, 4, 0))
start.set_actor_label("Fx_Start")

levels.save_current_level()
"stage ready"
