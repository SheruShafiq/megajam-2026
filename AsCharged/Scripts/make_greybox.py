# Builds the grey-box rehearsal room: L_Main, a floor, four walls, two pillars, practical lights,
# fixed exposure, a start point and one practice partner. Run once in the editor:
#   python tools/uemcp.py py AsCharged/Scripts/make_greybox.py
# Safe to run again: it rebuilds the level from nothing.
import unreal

MAP = "/Game/Maps/L_Main"
MAT_DIR = "/Game/Look"

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def flat_material():
    """One plain lit material with a Color parameter; every grey-box surface is an instance of it."""
    path = MAT_DIR + "/M_Flat"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mat = tools.create_asset("M_Flat", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.3, 0.3, 0.3, 1.0))
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 250)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.85)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


def instance(name, rgb, roughness=0.85):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        inst = eal.load_asset(path)
    else:
        inst = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        inst.set_editor_property("parent", flat_material())
    mel.set_material_instance_vector_parameter_value(inst, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(inst, "Roughness", roughness)
    eal.save_asset(path)
    return inst


CUBE = eal.load_asset("/Engine/BasicShapes/Cube")


def box(label, centre, size_cm, material):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*centre), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(CUBE)
    comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(size_cm[0] / 100.0, size_cm[1] / 100.0, size_cm[2] / 100.0))
    return actor


def lamp(label, at, candela, rgb, radius=1400.0):
    actor = actors.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*at), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    comp = actor.point_light_component
    comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    comp.set_editor_property("intensity", candela)
    comp.set_editor_property("light_color", unreal.Color(r=int(rgb[0] * 255), g=int(rgb[1] * 255), b=int(rgb[2] * 255), a=255))
    comp.set_editor_property("attenuation_radius", radius)
    comp.set_editor_property("source_radius", 12.0)
    return actor


if eal.does_asset_exist(MAP):
    current = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not current or current.get_path_name().split(".")[0] != MAP:
        levels.load_level(MAP)       # refuses when the open level has unsaved changes, so skip it if we are already there
    for a in actors.get_all_level_actors():
        if not isinstance(a, unreal.WorldSettings) and a.get_class().get_name() != "Brush":
            actors.destroy_actor(a)
else:
    levels.new_level(MAP)

floor = instance("MI_Floor", (0.16, 0.15, 0.14), 0.7)
wall = instance("MI_Wall", (0.30, 0.29, 0.27), 0.9)
dark = instance("MI_Dark", (0.06, 0.06, 0.07), 0.6)

HALF = 1100.0      # the room is 22 m square
TALL = 420.0
box("Floor", (0, 0, -25), (2 * HALF + 100, 2 * HALF + 100, 50), floor)
box("Wall_N", (HALF + 25, 0, TALL / 2), (50, 2 * HALF + 100, TALL), wall)
box("Wall_S", (-HALF - 25, 0, TALL / 2), (50, 2 * HALF + 100, TALL), wall)
box("Wall_E", (0, HALF + 25, TALL / 2), (2 * HALF + 100, 50, TALL), wall)
box("Wall_W", (0, -HALF - 25, TALL / 2), (2 * HALF + 100, 50, TALL), wall)
box("Pillar_A", (250, -520, TALL / 2), (70, 70, TALL), dark)
box("Pillar_B", (-250, 520, TALL / 2), (70, 70, TALL), dark)
box("Crate", (-150, -700, 50), (140, 100, 100), dark)

lamp("Lamp_Centre", (0, 0, 360), 1600.0, (1.0, 0.86, 0.68), 1700.0)
lamp("Lamp_Far", (750, 600, 340), 900.0, (1.0, 0.80, 0.60))
lamp("Lamp_Near", (-750, -600, 340), 700.0, (0.72, 0.82, 1.0))

ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
ppv.set_actor_label("Look_Global")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
# Fixed exposure: a game made of hard cuts must not let the eye adapt across them.
s.set_editor_property("override_auto_exposure_min_brightness", True)
s.set_editor_property("override_auto_exposure_max_brightness", True)
s.set_editor_property("auto_exposure_min_brightness", 5.0)
s.set_editor_property("auto_exposure_max_brightness", 5.0)
s.set_editor_property("override_motion_blur_amount", True)
s.set_editor_property("motion_blur_amount", 0.0)
ppv.set_editor_property("settings", s)

start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-600, 0, 100), unreal.Rotator(0, 0, 0))
start.set_actor_label("Start")

enemy_class = unreal.load_class(None, "/Script/AsCharged.ACEnemy")
partner = actors.spawn_actor_from_class(enemy_class, unreal.Vector(450, 0, 100), unreal.Rotator(0, 180, 0))
partner.set_actor_label("PracticePartner")

# Pose dummies: one of each body, outside the room, never shipped. bake_poses.py photographs them.
for index, (label, mesh_path) in enumerate([
        ("PoseDummy_accused", "/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused"),
        ("PoseDummy_wife", "/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife")]):
    if not eal.does_asset_exist(mesh_path):
        continue
    dummy = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0.0, 4000.0 + index * 600.0, 0.0), unreal.Rotator(0, 0, 0))
    dummy.set_actor_label(label)
    dummy.skeletal_mesh_component.set_skinned_asset_and_update(eal.load_asset(mesh_path))
    dummy.set_editor_property("tags", [unreal.Name("PoseDummy")])   # the game mode removes these when play begins

levels.save_current_level()
[a.get_actor_label() for a in actors.get_all_level_actors()]
