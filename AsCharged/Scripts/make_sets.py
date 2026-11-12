# Builds every set of the film in one map, L_Main, as grey boxes: the practice room, the court,
# the bedroom, the roof and the front of the house. Run in the editor:
#   python tools/uemcp.py py AsCharged/Scripts/make_sets.py
# Safe to run again: it rebuilds the level from nothing.
#
# The sets stand apart from each other, like sets on a sound stage. Nothing connects them:
# the film moves between them by cutting. Each room's walls are tagged "Cutaway": when a camera
# stands outside a room the game lifts the wall in its way out of the picture (it keeps its shadow).
# Marks (where bodies stand) and shots (where cameras stand) carry tags the director looks up.
import unreal

MAP = "/Game/Maps/L_Main"
MAT_DIR = "/Game/Look"

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def flat_material():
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


def glow_material():
    """Unlit light: bullets, sparks, anything that is a line of light."""
    path = MAT_DIR + "/M_Glow"
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    mat = tools.create_asset("M_Glow", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -500, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 0.82, 0.5, 1.0))
    power = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -500, 250)
    power.set_editor_property("parameter_name", "Power")
    power.set_editor_property("default_value", 40.0)
    times = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -250, 100)
    mel.connect_material_expressions(color, "", times, "A")
    mel.connect_material_expressions(power, "", times, "B")
    mel.connect_material_property(times, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


CUBE = eal.load_asset("/Engine/BasicShapes/Cube")


def V(origin, x, y, z):
    return unreal.Vector(origin[0] + x, origin[1] + y, origin[2] + z)


def box(label, origin, centre, size_cm, material, cutaway=False):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(origin, *centre), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(CUBE)
    comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(size_cm[0] / 100.0, size_cm[1] / 100.0, size_cm[2] / 100.0))
    if cutaway:
        actor.set_editor_property("tags", [unreal.Name("Cutaway")])
        comp.set_editor_property("cast_hidden_shadow", True)
        comp.set_editor_property("affect_indirect_lighting_while_hidden", True)
    return actor


def room(name, origin, size_x, size_y, height, wall, floor, ceiling=None):
    """Floor, four walls that can be lifted out, and a lid. Inside size; origin is the middle of the floor."""
    hx, hy, t = size_x / 2.0, size_y / 2.0, 30.0
    box(name + "_Floor", origin, (0, 0, -t / 2), (size_x + 2 * t, size_y + 2 * t, t), floor)
    box(name + "_Wall_PX", origin, (hx + t / 2, 0, height / 2), (t, size_y + 2 * t, height), wall, True)
    box(name + "_Wall_NX", origin, (-hx - t / 2, 0, height / 2), (t, size_y + 2 * t, height), wall, True)
    box(name + "_Wall_PY", origin, (0, hy + t / 2, height / 2), (size_x + 2 * t, t, height), wall, True)
    box(name + "_Wall_NY", origin, (0, -hy - t / 2, height / 2), (size_x + 2 * t, t, height), wall, True)
    if ceiling:
        box(name + "_Lid", origin, (0, 0, height + t / 2), (size_x + 2 * t, size_y + 2 * t, t), ceiling)


def lamp(label, origin, at, candela, rgb, radius=1400.0):
    actor = actors.spawn_actor_from_class(unreal.PointLight, V(origin, *at), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    comp = actor.point_light_component
    comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    comp.set_editor_property("intensity", candela)
    comp.set_editor_property("light_color", unreal.Color(r=int(rgb[0] * 255), g=int(rgb[1] * 255), b=int(rgb[2] * 255), a=255))
    comp.set_editor_property("attenuation_radius", radius)
    comp.set_editor_property("source_radius", 12.0)
    return actor


def mark(tag, origin, at, yaw):
    """Where a body stands (its feet), and which way it faces."""
    actor = actors.spawn_actor_from_class(unreal.TargetPoint, V(origin, at[0], at[1], at[2] if len(at) > 2 else 0.0), unreal.Rotator(0, 0, yaw))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_label(tag)
    actor.set_editor_property("tags", [unreal.Name(tag)])
    return actor


def shot(tag, origin, at, look_at, lens):
    """Where a camera stands and what it looks at."""
    start, target = V(origin, *at), V(origin, *look_at)
    actor = actors.spawn_actor_from_class(unreal.CameraActor, start, unreal.MathLibrary.find_look_at_rotation(start, target))
    actor.set_actor_label(tag)
    actor.set_editor_property("tags", [unreal.Name(tag)])
    cam = actor.camera_component
    cam.set_editor_property("field_of_view", lens)
    cam.set_editor_property("constrain_aspect_ratio", False)
    return actor


def fighter(label, class_path, origin, at, yaw, body, tag=None):
    cls = unreal.load_class(None, class_path)
    actor = actors.spawn_actor_from_class(cls, V(origin, at[0], at[1], 95.0), unreal.Rotator(0, 0, 0))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_label(label)
    actor.set_editor_property("Body", body)
    if tag:
        actor.set_editor_property("tags", [unreal.Name(tag)])
    return actor


# ------------------------------------------------------------------------------------------------
if eal.does_asset_exist(MAP):
    current = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not current or current.get_path_name().split(".")[0] != MAP:
        levels.load_level(MAP)
    for a in actors.get_all_level_actors():
        if not isinstance(a, unreal.WorldSettings) and a.get_class().get_name() != "Brush":
            actors.destroy_actor(a)
else:
    levels.new_level(MAP)

floor = instance("MI_Floor", (0.16, 0.15, 0.14), 0.7)
wall = instance("MI_Wall", (0.30, 0.29, 0.27), 0.9)
dark = instance("MI_Dark", (0.06, 0.06, 0.07), 0.6)
wood = instance("MI_Wood", (0.20, 0.11, 0.06), 0.55)
plaster = instance("MI_Plaster", (0.42, 0.38, 0.32), 0.95)
stone = instance("MI_Stone", (0.22, 0.22, 0.24), 0.8)
glow_material()

# ---- the practice room (beat 0): where the fight is tuned
REH = (0.0, 0.0, 0.0)
room("Rehearsal", REH, 2200, 2200, 420, wall, floor, dark)
box("Rehearsal_Pillar_A", REH, (250, -520, 210), (70, 70, 420), dark)
box("Rehearsal_Pillar_B", REH, (-250, 520, 210), (70, 70, 420), dark)
lamp("Rehearsal_Lamp_Centre", REH, (0, 0, 360), 1600.0, (1.0, 0.86, 0.68), 1700.0)
lamp("Rehearsal_Lamp_Far", REH, (750, 600, 340), 900.0, (1.0, 0.80, 0.60))
lamp("Rehearsal_Lamp_Near", REH, (-750, -600, 340), 700.0, (0.72, 0.82, 1.0))
start = actors.spawn_actor_from_class(unreal.PlayerStart, V(REH, -600, 0, 100), unreal.Rotator(0, 0, 0))
start.set_actor_label("Start")
fighter("PracticePartner", "/Script/AsCharged.ACEnemy", REH, (450, 0), 180, unreal.ACBody.WIFE)

# ---- the court: the bench looms, the dock is small
COURT = (0.0, -9000.0, 0.0)
room("Court", COURT, 1800, 1400, 700, stone, floor, dark)
box("Court_Platform", COURT, (770, 0, 55), (260, 520, 110), wood)
box("Court_Bench", COURT, (610, 0, 112), (60, 420, 224), wood)
box("Court_BenchCap", COURT, (600, 0, 231), (90, 450, 14), dark)
box("Court_DockRail", COURT, (-130, 0, 52), (14, 170, 104), wood)
box("Court_DockSide_L", COURT, (-200, 85, 52), (150, 12, 104), wood)
box("Court_DockSide_R", COURT, (-200, -85, 52), (150, 12, 104), wood)
for row in range(3):
    for side in (-1, 1):
        box("Court_Gallery_%d_%s" % (row, "L" if side > 0 else "R"), COURT, (-520 - row * 110, side * 430, 24), (56, 420, 48), wood)
lamp("Court_Key", COURT, (350, 0, 640), 3200.0, (0.86, 0.90, 1.0), 2600.0)
lamp("Court_DockLamp", COURT, (-200, 0, 330), 520.0, (1.0, 0.84, 0.62), 700.0)
mark("Mark_Dock", COURT, (-205, 0), 0)
mark("Mark_Judge", COURT, (668, 0, 110), 180)
shot("Shot_CourtWide", COURT, (-640, 160, 165), (640, 0, 250), 38.0)
shot("Shot_CourtBench", COURT, (-100, -150, 170), (668, 0, 266), 15.0)    # from the dock, up at the bench: a long lens
shot("Shot_CourtDock", COURT, (520, 130, 380), (-205, 0, 120), 24.0)
judge = fighter("Judge", "/Script/AsCharged.ACExtra", COURT, (668, 0), 180, unreal.ACBody.FACELESS, "Judge")
judge.set_actor_location(V(COURT, 668, 0, 110 + 92), False, True)
judge.set_editor_property("StartPose", "Preside")
judge.set_editor_property("RightHeld", unreal.ACHeld.GAVEL)
for row in range(3):
    for side in (-1, 1):
        for seat in range(4):
            watcher = fighter("Gallery_%d_%s_%d" % (row, "L" if side > 0 else "R", seat), "/Script/AsCharged.ACExtra", COURT,
                              (-520 - row * 110 + 45, side * (290 + seat * 95)), -90 * side, unreal.ACBody.FACELESS)
            watcher.set_editor_property("StartPose", "Watch")

# ---- the bedroom: where she is waiting
BED = (9000.0, 0.0, 0.0)
room("Bedroom", BED, 900, 700, 300, plaster, wood, dark)
box("Bedroom_Bed", BED, (270, -230, 28), (210, 160, 56), dark)
box("Bedroom_Wardrobe", BED, (340, -305, 105), (130, 60, 210), wood)
box("Bedroom_Table", BED, (-380, -250, 35), (60, 60, 70), wood)
lamp("Bedroom_Lamp", BED, (-360, -240, 110), 420.0, (1.0, 0.78, 0.52), 800.0)
lamp("Bedroom_Window", BED, (300, 120, 230), 190.0, (0.62, 0.74, 1.0), 900.0)
mark("Mark_BedroomEnter", BED, (-300, 40), 0)
mark("Mark_WifeStart", BED, (190, 20), 180)
mark("Mark_Frag1_Accused", BED, (-30, 40), 0)
mark("Mark_Frag1_Wife", BED, (105, 40), 180)
shot("Shot_Frag1", BED, (40, 900, 108), (40, 40, 100), 28.0)
mark("Mark_Duel_Accused", BED, (-60, 30), 0)
mark("Mark_Duel_Wife", BED, (190, 20), 180)
mark("Mark_BedroomDoor", BED, (-390, -150), 20)
shot("Shot_BedroomDoor", BED, (60, 120, 150), (-390, -150, 140), 30.0)
brother = fighter("Brother", "/Script/AsCharged.ACEnemy", BED, (-390, -150), 20, unreal.ACBody.BROTHER, "Brother")
brother.set_editor_property("bRanged", True)
fighter("Wife", "/Script/AsCharged.ACEnemy", BED, (190, 20), 180, unreal.ACBody.WIFE, "Wife")

# ---- the roof: an edge and the dark past it
ROOF = (9000.0, 9000.0, 0.0)
box("Roof_Slab", ROOF, (0, 0, -20), (1400, 1000, 40), stone)
box("Roof_Parapet_NX", ROOF, (-690, 0, 22), (20, 1000, 44), stone)
box("Roof_Parapet_PY", ROOF, (0, 490, 22), (1400, 20, 44), stone)
box("Roof_Parapet_NY", ROOF, (0, -490, 22), (1400, 20, 44), stone)
box("Roof_Chimney", ROOF, (-300, 260, 110), (110, 110, 220), dark)
box("Roof_Hatch", ROOF, (-520, -260, 60), (160, 130, 120), dark)
lamp("Roof_Moon", ROOF, (350, 500, 520), 5200.0, (0.60, 0.72, 1.0), 2600.0)
lamp("Roof_Rim", ROOF, (500, -420, 260), 900.0, (0.78, 0.86, 1.0), 1200.0)
mark("Mark_Frag2_Accused", ROOF, (330, 0), 0)
mark("Mark_Frag2_Brother", ROOF, (650, 0), 180)
mark("Mark_Roof_Accused", ROOF, (-420, 0), 0)
mark("Mark_Roof_Brother", ROOF, (420, 0), 180)
shot("Shot_RoofWide", ROOF, (-100, 900, 240), (200, 0, 100), 40.0)
shot("Shot_Frag2", ROOF, (490, 950, 118), (490, 0, 104), 28.0)

# ---- the front of the house: a door, a path, the night
FRONT = (-9000.0, 9000.0, 0.0)
box("Front_Ground", FRONT, (0, 0, -20), (3000, 2400, 40), floor)
box("Front_Facade", FRONT, (360, 0, 300), (60, 1300, 600), plaster)
box("Front_Door", FRONT, (327, 0, 110), (8, 110, 220), dark)
box("Front_Step", FRONT, (290, 0, 8), (80, 170, 16), stone)
lamp("Front_DoorLight", FRONT, (230, 0, 170), 900.0, (1.0, 0.62, 0.30), 1100.0)
lamp("Front_Night", FRONT, (-500, -300, 600), 1500.0, (0.58, 0.70, 1.0), 2400.0)
mark("Mark_Frag3_Accused", FRONT, (-60, 0), 180)
shot("Shot_Frag3", FRONT, (-640, 100, 122), (-60, 0, 108), 34.0)

# ---- the kitchen: the last warm minute
KIT = (-9000.0, 0.0, 0.0)
room("Kitchen", KIT, 860, 620, 290, plaster, wood, dark)
box("Kitchen_Table", KIT, (40, 0, 38), (190, 95, 76), wood)
box("Kitchen_Chair_A", KIT, (40, 95, 24), (46, 46, 48), dark)
box("Kitchen_Chair_B", KIT, (40, -95, 24), (46, 46, 48), dark)
box("Kitchen_Counter", KIT, (-120, 280, 45), (420, 56, 90), wood)
box("Kitchen_Stove", KIT, (230, 280, 48), (90, 56, 96), dark)
box("Kitchen_StairDoor", KIT, (428, -150, 110), (6, 100, 220), dark)
lamp("Kitchen_Lamp", KIT, (40, 0, 215), 620.0, (1.0, 0.80, 0.52), 900.0)
lamp("Kitchen_Stove_Glow", KIT, (230, 240, 130), 160.0, (1.0, 0.55, 0.25), 420.0)
mark("Mark_HomeEnter", KIT, (-360, -40), 0)
mark("Mark_HomeTable", KIT, (40, 0), 0)
mark("Mark_HomeWife", KIT, (190, 190), -150)
mark("Mark_HomeBrother", KIT, (150, -160), 150)
mark("Mark_HomeStairs", KIT, (370, -150), 0)

# ---- the dream: the court and the house, wrong, and a crowd in the same suit
DREAM = (0.0, 18000.0, 0.0)
red = instance("MI_DreamRed", (0.20, 0.03, 0.03), 0.8)
room("Dream", DREAM, 5600, 1500, 800, red, dark, dark)
for i in range(9):
    box("Dream_Pillar_%d_L" % i, DREAM, (-2300 + i * 560, 600, 400), (60, 60, 800), dark)
    box("Dream_Pillar_%d_R" % i, DREAM, (-2300 + i * 560, -600, 400), (60, 60, 800), dark)
box("Dream_Bench", DREAM, (2500, 0, 112), (60, 420, 224), wood)
box("Dream_Platform", DREAM, (2650, 0, 55), (260, 520, 110), wood)
box("Dream_Bed", DREAM, (-900, 380, 150), (210, 160, 56), dark)
box("Dream_Table", DREAM, (300, -420, 300), (190, 95, 76), wood)
box("Dream_Door", DREAM, (1300, 300, 380), (110, 8, 220), dark)
for i in range(7):
    lamp("Dream_Lamp_%d" % i, DREAM, (-2400 + i * 800, 0, 620), 1500.0, (1.0, 0.22, 0.16), 1400.0)
mark("Mark_DreamStart", DREAM, (-2500, 0), 0)
mark("Mark_DreamEnd", DREAM, (2330, 0), 0)
shot("Shot_DreamWide", DREAM, (-2760, 0, 230), (-1200, 0, 110), 62.0)
shot("Shot_DreamJudge", DREAM, (2400, 900, 150), (2440, 0, 150), 30.0)
dream_judge = fighter("DreamJudge", "/Script/AsCharged.ACExtra", DREAM, (2560, 0), 180, unreal.ACBody.FACELESS, "DreamJudge")
dream_judge.set_actor_location(V(DREAM, 2560, 0, 110 + 92), False, True)
dream_judge.set_editor_property("StartPose", "Preside")
dream_judge.set_editor_property("RightHeld", unreal.ACHeld.GAVEL)
for row in range(8):
    for col in range(3):
        figure = fighter("Crowd_%d_%d" % (row, col), "/Script/AsCharged.ACExtra", DREAM,
                         (-2000 + row * 420 + (col % 2) * 110, (col - 1) * 330), 180, unreal.ACBody.FACELESS, "Crowd")
        figure.set_editor_property("StartPose", "Watch")

# ---- the look that holds across every cut
ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
ppv.set_actor_label("Look_Global")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")
# Fixed exposure: a film made of hard cuts must not let the eye adapt across them.
s.set_editor_property("override_auto_exposure_min_brightness", True)
s.set_editor_property("override_auto_exposure_max_brightness", True)
s.set_editor_property("auto_exposure_min_brightness", 5.0)
s.set_editor_property("auto_exposure_max_brightness", 5.0)
s.set_editor_property("override_motion_blur_amount", True)
s.set_editor_property("motion_blur_amount", 0.0)
ppv.set_editor_property("settings", s)

# ---- pose dummies: one of each body, far from every set. bake_poses.py photographs them.
for index, (label, mesh_path) in enumerate([
        ("PoseDummy_accused", "/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused"),
        ("PoseDummy_wife", "/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife"),
        ("PoseDummy_brother", "/Game/Characters/Brother/brother_ue/SkeletalMeshes/SK_Brother"),
        ("PoseDummy_faceless", "/Game/Characters/Faceless/faceless_ue/SkeletalMeshes/SK_Faceless")]):
    if not eal.does_asset_exist(mesh_path):
        continue
    dummy = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(-20000.0, index * 600.0, 0.0), unreal.Rotator(0, 0, 0))
    dummy.set_actor_label(label)
    dummy.skeletal_mesh_component.set_skinned_asset_and_update(eal.load_asset(mesh_path))
    dummy.set_editor_property("tags", [unreal.Name("PoseDummy")])   # the game mode removes these when play begins

levels.save_current_level()
len(actors.get_all_level_actors())
