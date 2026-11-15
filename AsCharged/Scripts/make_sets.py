# Builds every set of the film in one map, L_Main: the practice room, the court, the kitchen,
# the bedroom, the roof, the front of the house and the hall of the last charge. Run in the editor:
#   python tools/uemcp.py py AsCharged/Scripts/make_sets.py
# Safe to run again: it rebuilds the level from nothing.
#
# The sets stand apart from each other, like sets on a sound stage. Nothing connects them:
# the film moves between them by cutting. Each room's walls are tagged "Cutaway": when a camera
# stands outside a room the game lifts the wall in its way out of the picture (it keeps its shadow).
# Marks (where bodies stand) and shots (where cameras stand) carry tags the director looks up.
#
# The look: every set has one colour of light and is mostly dark. Shapes are plain boxes painted
# with one flat, slightly uneven colour. Nothing here is a downloaded asset.
import os as _os_local
import math
import random

import unreal

MAP = "/Game/Maps/L_Main"
MAT_DIR = "/Game/Look"

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
random.seed(1112)   # the same skyline every time


# ------------------------------------------------------------------------------------------------ materials
def paint_material():
    """One lit material: a flat colour broken up by slow noise in world space, like a painted flat."""
    path = MAT_DIR + "/M_Paint"
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset("M_Paint", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.3, 0.3, 0.3, 1.0))
    noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -700, 220)
    noise.set_editor_property("scale", 0.008)
    noise.set_editor_property("levels", 3)
    noise.set_editor_property("output_min", 0.88)
    noise.set_editor_property("output_max", 1.08)
    times = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, 80)
    mel.connect_material_expressions(color, "", times, "A")
    mel.connect_material_expressions(noise, "", times, "B")
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 420)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.85)
    # Metal: brass that glints, standing water and glass that hold the lights of the night in them.
    metal = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 560)
    metal.set_editor_property("parameter_name", "Metallic")
    metal.set_editor_property("default_value", 0.0)
    mel.connect_material_property(times, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


def glow_material():
    """Unlit light: bullets, sparks, lamp shades, windows, the moon."""
    path = MAT_DIR + "/M_Glow"
    if eal.does_asset_exist(path):
        mat = eal.load_asset(path)
        if not mat.get_editor_property("used_with_instanced_static_meshes"):
            mat.set_editor_property("used_with_instanced_static_meshes", True)   # the sparks are instances
            mel.recompile_material(mat)
            eal.save_asset(path)
        return mat
    mat = tools.create_asset("M_Glow", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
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


SKY_CODE = """
float3 d = normalize(Dir);
float up = saturate(d.z);
// The night itself: almost black overhead, a paler band low down, and the town's glow lying on the horizon.
float3 sky = lerp(float3(0.020, 0.030, 0.070), float3(0.004, 0.006, 0.016), pow(up, 0.45));
sky += float3(0.10, 0.045, 0.015) * pow(saturate(1.0 - abs(d.z) * 6.0), 3.0);
// Nov 15 (his notes 15, 25: the sky through the house's windows): at the film's exposure (mid grey 5) this night was
// pure black from indoors. Lift raises the night and the town's glow for a sky seen through a window; stars, moon as before.
sky *= Lift;
// Stars: a grid is laid through the sky's shell and one cell in twenty holds a star, each with its own place
// in the cell, size, brightness, tint and slow flicker. No two frames of sky are the same and none is stored.
float3 p = d * 90.0;
float3 cell = floor(p);
float3 h = frac(sin(float3(dot(cell, float3(127.1, 311.7, 74.7)), dot(cell, float3(269.5, 183.3, 246.1)),
                           dot(cell, float3(113.5, 271.9, 124.6)))) * 43758.5453);
float size = lerp(0.06, 0.15, h.y * h.y);
float star = step(0.93, h.x) * saturate(1.0 - length(frac(p) - 0.5 - (h - 0.5) * 0.5) / size);
star = star * star * (0.6 + 0.4 * sin(T * (1.0 + 3.0 * h.z) + h.y * 40.0));
// (First try: a third of this brightness and smaller. On the roof one could count four stars.)
sky += lerp(float3(0.75, 0.85, 1.0), float3(1.0, 0.90, 0.75), h.z) * star * lerp(10.0, 60.0, h.y * h.y) * saturate(d.z * 6.0 + 0.2);
// The moon: a pale disc, darker toward its rim and where its seas lie, in a wide thin halo.
float3 md = normalize(MoonDir);
float m = dot(d, md);
float3 mu = normalize(cross(md, float3(0.0, 0.0, 1.0)));
float2 on = float2(dot(d, mu), dot(d, cross(md, mu))) / MoonSize;
float r = length(on);
float disc = saturate((1.0 - r) * 40.0) * step(0.0, m);
float seas = Texture2DSample(Tex, TexSampler, on * 0.22 + 0.5).r;
float3 face = float3(0.85, 0.92, 1.0) * lerp(0.62, 1.0, smoothstep(0.35, 0.62, seas)) * (0.55 + 0.45 * sqrt(saturate(1.0 - r * r)));
float halo = (pow(saturate(m), 900.0) * 0.5 + pow(saturate(m), 90.0) * 0.06) * (1.0 - disc);
sky = lerp(sky, face * 14.0, disc * Moon) + float3(0.55, 0.70, 1.0) * halo * Moon;
return sky;
"""


def sky_material():
    """The night sky, drawn by one unlit material on the inside of a great sphere round an outdoor set: the
    dark, the town's glow on the horizon, stars, the moon. It replaces 190 small glowing balls and a big one."""
    path = MAT_DIR + "/M_NightSky"
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset("M_NightSky", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)   # it is seen from inside
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -400, 0)
    node.set_editor_property("code", SKY_CODE.strip())
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for pin in ("Dir", "T", "MoonDir", "MoonSize", "Moon", "Tex", "Lift"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", pin)
        pins.append(item)
    node.set_editor_property("inputs", pins)
    where = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1000, -200)
    middle = mel.create_material_expression(mat, unreal.MaterialExpressionObjectPositionWS, -1000, -80)
    out = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -750, -140)
    mel.connect_material_expressions(where, "", out, "A")
    mel.connect_material_expressions(middle, "", out, "B")
    clock = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -750, 20)
    moon_dir = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -750, 140)
    moon_dir.set_editor_property("parameter_name", "MoonDir")
    moon_dir.set_editor_property("default_value", unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    moon_size = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -750, 360)
    moon_size.set_editor_property("parameter_name", "MoonSize")
    moon_size.set_editor_property("default_value", 0.042)
    moon = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -750, 460)
    moon.set_editor_property("parameter_name", "Moon")
    moon.set_editor_property("default_value", 0.0)
    picture = mel.create_material_expression(mat, unreal.MaterialExpressionTextureObject, -750, 560)
    picture.set_editor_property("texture", eal.load_asset("/Game/FX/T_FXNoise"))   # made by make_fx.py: run that first
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_expressions(out, "", node, "Dir")
    mel.connect_material_expressions(clock, "", node, "T")
    mel.connect_material_expressions(moon_dir, "", node, "MoonDir")
    mel.connect_material_expressions(moon_size, "", node, "MoonSize")
    mel.connect_material_expressions(moon, "", node, "Moon")
    mel.connect_material_expressions(picture, "", node, "Tex")
    lift = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -750, 660)
    lift.set_editor_property("parameter_name", "Lift")
    lift.set_editor_property("default_value", 1.0)
    mel.connect_material_expressions(lift, "", node, "Lift")
    mel.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


PAINT = paint_material()
GLOW = glow_material()
SKY = sky_material()


MOON_CODE = """
// L3 (his word, Nov 15): the moon comes in through a window with a tree outside it and rain on the glass. The branches
// (a generated silhouette, fal z-image) sway a little in the wind; their shadow is soft, as from far off (a blurred mip);
// rain runs down the pane as dark threads drifting slowly. Never black: a shadow in moonlight is only less light.
float2 sway = float2(sin(T * 0.55) * 0.012 + sin(T * 1.31) * 0.004, sin(T * 0.47 + 1.7) * 0.007);
float branches = Texture2DSampleBias(Gobo, GoboSampler, UV * 0.9 + float2(0.05, 0.02) + sway, 2.2).r;
float2 r = float2(UV.x * 7.0, UV.y * 1.6 - T * 0.11);
float rain = Texture2DSample(Noise, NoiseSampler, r).g;
rain = smoothstep(0.62, 0.80, rain) * (0.6 + 0.4 * sin(UV.x * 90.0));
float lit = lerp(0.30, 1.0, branches) * (1.0 - 0.28 * rain);
return lit.xxx;
"""


def moon_light_function():
    """L3: the light function on the moonlight that comes in at the bedroom's and the kitchen's windows."""
    tex_path = MAT_DIR + "/T_MoonBranches"
    src = _os_local.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "Look", "T_MoonBranches.png")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", MAT_DIR)
    task.set_editor_property("destination_name", "T_MoonBranches")
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    gobo = eal.load_asset(tex_path)
    gobo.set_editor_property("srgb", False)
    gobo.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
    eal.save_asset(tex_path)
    path = MAT_DIR + "/M_MoonLight"
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset("M_MoonLight", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -400, 0)
    node.set_editor_property("code", MOON_CODE.strip())
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for pin in ("UV", "T", "Gobo", "Noise"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", pin)
        pins.append(item)
    node.set_editor_property("inputs", pins)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -800, -120)
    clock = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -800, 0)
    g = mel.create_material_expression(mat, unreal.MaterialExpressionTextureObject, -800, 120)
    g.set_editor_property("texture", gobo)
    g.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE)
    n = mel.create_material_expression(mat, unreal.MaterialExpressionTextureObject, -800, 260)
    n.set_editor_property("texture", eal.load_asset("/Game/FX/T_FXNoise"))
    n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_expressions(uv, "", node, "UV")
    mel.connect_material_expressions(clock, "", node, "T")
    mel.connect_material_expressions(g, "", node, "Gobo")
    mel.connect_material_expressions(n, "", node, "Noise")
    mel.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


MOON_LIGHT = moon_light_function()


def _instance(name, parent):
    path = MAT_DIR + "/" + name
    if eal.does_asset_exist(path):
        inst = eal.load_asset(path)
    else:
        inst = tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if inst.get_editor_property("parent") != parent:
        inst.set_editor_property("parent", parent)
    return inst, path


def paint(name, rgb, roughness=0.85, metallic=0.0):
    inst, path = _instance("MI_" + name, PAINT)
    mel.set_material_instance_vector_parameter_value(inst, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(inst, "Roughness", roughness)
    mel.set_material_instance_scalar_parameter_value(inst, "Metallic", metallic)
    eal.save_asset(path)
    return inst


def glow(name, rgb, power):
    inst, path = _instance("MI_Glow_" + name, GLOW)
    mel.set_material_instance_vector_parameter_value(inst, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    mel.set_material_instance_scalar_parameter_value(inst, "Power", power)
    eal.save_asset(path)
    return inst


# ------------------------------------------------------------------------------------------------ building blocks
CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
SPHERE = eal.load_asset("/Engine/BasicShapes/Sphere")
CYLINDER = eal.load_asset("/Engine/BasicShapes/Cylinder")


def V(origin, x, y, z):
    return unreal.Vector(origin[0] + x, origin[1] + y, origin[2] + z)


def box(label, origin, centre, size_cm, material, cutaway=False, rot=(0, 0, 0), mesh=None, shadow=True):
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(origin, *centre), unreal.Rotator(0, 0, 0))
    actor.set_actor_rotation(unreal.Rotator(roll=rot[2], pitch=rot[0], yaw=rot[1]), False)
    actor.set_actor_label(label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh or CUBE)
    comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(size_cm[0] / 100.0, size_cm[1] / 100.0, size_cm[2] / 100.0))
    if not shadow:
        comp.set_editor_property("cast_shadow", False)
    if cutaway:
        actor.set_editor_property("tags", [unreal.Name("Cutaway")])
        comp.set_editor_property("cast_hidden_shadow", True)
        comp.set_editor_property("affect_indirect_lighting_while_hidden", True)
        # The shoulder camera passes through stage walls; the game lifts out the one in its way.
        comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
    return actor


def prop(label, origin, at, yaw, name, solid=True, scale=None):
    """A generated piece of furniture (Hyper3D Rodin; fitted by the second session, Handoff/props). Its origin is
    the middle of its footprint on the floor. Returns None where the piece has not been imported
    (`import_assets.py --only furniture`), so a set can fall back to its boxes."""
    path = "/Game/Props/Set/SM_%s/StaticMeshes/SM_Set_%s" % (name, name)
    if not eal.does_asset_exist(path):
        return None
    mesh = eal.load_asset(path)
    meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if solid and meshes.get_simple_collision_count(mesh) == 0:
        # Furniture stops feet and bullets. Collision set on an actor does not survive a level load: it goes on the mesh.
        meshes.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
        eal.save_loaded_asset(mesh)
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(origin, at[0], at[1], at[2] if len(at) > 2 else 0.0), unreal.Rotator(0, 0, 0))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_label(label)
    if scale:
        actor.set_actor_scale3d(unreal.Vector(*scale))
    actor.static_mesh_component.set_static_mesh(mesh)
    return actor


def cut_away(actor):
    """What box(..., cutaway=True) does, for a prop: the game lifts it out when it stands in a camera's way."""
    comp = actor.static_mesh_component
    actor.set_editor_property("tags", [unreal.Name("Cutaway")])
    comp.set_editor_property("cast_hidden_shadow", True)
    comp.set_editor_property("affect_indirect_lighting_while_hidden", True)
    comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
    return actor


def room(name, origin, size_x, size_y, height, wall, floor, ceiling=None, doors=()):
    """Floor, four walls that can be lifted out, and a lid. Inside size; origin is the middle of the floor.
    doors: (side, along, width, tall) openings cut through a wall, side "PX" "NX" "PY" "NY", along measured on the
    wall's own axis from the room's middle; the wall is built as the pieces either side and the one over the top."""
    hx, hy, t = size_x / 2.0, size_y / 2.0, 30.0
    box(name + "_Floor", origin, (0, 0, -t / 2), (size_x + 2 * t, size_y + 2 * t, t), floor)
    holes = {d[0]: d[1:] for d in doors}
    for side, across, length in (("PX", hx + t / 2, size_y + 2 * t), ("NX", -hx - t / 2, size_y + 2 * t),
                                 ("PY", hy + t / 2, size_x + 2 * t), ("NY", -hy - t / 2, size_x + 2 * t)):
        along_x = side in ("PY", "NY")

        def piece(label, a0, a1, z0, z1):
            centre, size = (a0 + a1) / 2.0, a1 - a0
            if along_x:
                box(label, origin, (centre, across, (z0 + z1) / 2.0), (size, t, z1 - z0), wall, True)
            else:
                box(label, origin, (across, centre, (z0 + z1) / 2.0), (t, size, z1 - z0), wall, True)
        if side not in holes:
            piece(name + "_Wall_" + side, -length / 2, length / 2, 0, height)
            continue
        at, wide, tall = holes[side]
        piece(name + "_Wall_" + side, -length / 2, at - wide / 2, 0, height)
        piece(name + "_Wall_" + side + "_B", at + wide / 2, length / 2, 0, height)
        piece(name + "_Wall_" + side + "_Head", at - wide / 2, at + wide / 2, tall, height)
    if ceiling:
        box(name + "_Lid", origin, (0, 0, height + t / 2), (size_x + 2 * t, size_y + 2 * t, t), ceiling)


def _light(actor, label, candela, rgb, radius):
    actor.set_actor_label(label)
    comp = actor.get_component_by_class(unreal.LocalLightComponent)
    comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    comp.set_editor_property("intensity", candela)
    comp.set_editor_property("light_color", unreal.Color(r=int(rgb[0] * 255), g=int(rgb[1] * 255), b=int(rgb[2] * 255), a=255))
    comp.set_editor_property("attenuation_radius", radius)
    return comp


def lamp(label, origin, at, candela, rgb, radius=1400.0, shadows=True):
    actor = actors.spawn_actor_from_class(unreal.PointLight, V(origin, *at), unreal.Rotator(0, 0, 0))
    comp = _light(actor, label, candela, rgb, radius)
    comp.set_editor_property("source_radius", 12.0)
    comp.set_editor_property("cast_shadows", shadows)
    return actor


def kicker(label, origin, at, candela, rgb, radius=460.0):
    """A light for the figures only (lighting channel 1), hung over where they stand. Being close above, it
    falls on heads and shoulders and fades by the knees: an edge of light in every camera angle, and the
    set itself stays as dark as it was."""
    actor = lamp(label, origin, at, candela, rgb, radius, shadows=False)
    comp = actor.get_component_by_class(unreal.LocalLightComponent)
    channels = unreal.LightingChannels()
    channels.set_editor_property("channel0", False)
    channels.set_editor_property("channel1", True)
    comp.set_editor_property("lighting_channels", channels)
    comp.set_editor_property("volumetric_scattering_intensity", 0.0)
    return actor


def spot(label, origin, at, look_at, candela, rgb, cone, radius=3000.0):
    start, target = V(origin, *at), V(origin, *look_at)
    actor = actors.spawn_actor_from_class(unreal.SpotLight, start, unreal.MathLibrary.find_look_at_rotation(start, target))
    comp = _light(actor, label, candela, rgb, radius)
    comp.set_editor_property("outer_cone_angle", cone)
    comp.set_editor_property("inner_cone_angle", cone * 0.6)
    comp.set_editor_property("volumetric_scattering_intensity", 2.0)
    return actor


def mark(tag, origin, at, yaw):
    """Where a body stands (its feet), and which way it faces."""
    actor = actors.spawn_actor_from_class(unreal.TargetPoint, V(origin, at[0], at[1], at[2] if len(at) > 2 else 0.0), unreal.Rotator(0, 0, 0))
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


def fire(label, origin, at, candela, yaw, lit=False):
    """A fire (particles and its two lamps, see ACFire.h). yaw faces it away from the wall it burns against:
    the lamp that lights the place stands two metres out that way."""
    cls = unreal.load_class(None, "/Script/AsCharged.ACFire")
    actor = actors.spawn_actor_from_class(cls, V(origin, *at), unreal.Rotator(0, 0, 0))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_label(label)
    actor.set_editor_property("Candela", candela)
    actor.set_editor_property("bLit", lit)
    return actor


def table(name, origin, at, size, top_mat, leg_mat):
    x, y = at
    sx, sy, h = size
    box(name + "_Top", origin, (x, y, h - 3), (sx, sy, 6), top_mat)
    for dx in (-1, 1):
        for dy in (-1, 1):
            box("%s_Leg_%d%d" % (name, dx, dy), origin, (x + dx * (sx / 2 - 8), y + dy * (sy / 2 - 8), (h - 6) / 2), (7, 7, h - 6), leg_mat)


def chair(name, origin, at, yaw, mat):
    x, y = at
    box(name + "_Seat", origin, (x, y, 44), (42, 42, 5), mat, rot=(0, yaw, 0))
    for dx in (-1, 1):
        for dy in (-1, 1):
            box("%s_Leg_%d%d" % (name, dx, dy), origin, (x + dx * 17, y + dy * 17, 21), (4, 4, 42), mat)
    rad = math.radians(yaw)
    box(name + "_Back", origin, (x - 19 * math.cos(rad), y - 19 * math.sin(rad), 72), (4, 42, 52), mat, rot=(0, yaw, 0))


def window(name, origin, centre, width, height, facing, pane, frame):
    """A pane with a cross of bars, flat on a wall. facing: 'x' (on a wall across X) or 'y'."""
    x, y, z = centre
    if facing == "x":
        box(name + "_Pane", origin, (x, y, z), (3, width, height), pane, shadow=False)
        box(name + "_BarV", origin, (x, y, z), (6, 6, height + 10), frame, shadow=False)
        box(name + "_BarH", origin, (x, y, z), (6, width + 10, 6), frame, shadow=False)
    else:
        box(name + "_Pane", origin, (x, y, z), (width, 3, height), pane, shadow=False)
        box(name + "_BarV", origin, (x, y, z), (6, 6, height + 10), frame, shadow=False)
        box(name + "_BarH", origin, (x, y, z), (width + 10, 6, 6), frame, shadow=False)


def _inward(value):
    """Which way the room lies from a wall at this coordinate."""
    return -1.0 if value > 0 else 1.0


def skirting(name, origin, size_x, size_y, mat):
    """A board along the foot of each wall. Each stops short of the corners so it belongs to one wall only
    (what touches a stage wall is lifted out with it)."""
    hx, hy, short = size_x / 2.0, size_y / 2.0, 36.0
    box(name + "_Skirt_PX", origin, (hx - 1.5, 0, 6), (3, size_y - short, 12), mat, shadow=False)
    box(name + "_Skirt_NX", origin, (-hx + 1.5, 0, 6), (3, size_y - short, 12), mat, shadow=False)
    box(name + "_Skirt_PY", origin, (0, hy - 1.5, 6), (size_x - short, 3, 12), mat, shadow=False)
    box(name + "_Skirt_NY", origin, (0, -hy + 1.5, 6), (size_x - short, 3, 12), mat, shadow=False)


def picture(name, origin, centre, width, height, facing, frame, mat, shape=None):
    """Framed and flat on a wall: a frame, a mat, and one plain shape on it. Centre is on the wall's inner face."""
    x, y, z = centre
    if facing == "x":
        d = _inward(x)
        box(name + "_Frame", origin, (x + d * 2, y, z), (4, width, height), frame, shadow=False)
        box(name + "_Mat", origin, (x + d * 2.8, y, z), (4, width - 9, height - 9), mat, shadow=False)
        if shape:
            box(name + "_Shape", origin, (x + d * 3.4, y - width * 0.08, z - height * 0.1), (4, width * 0.42, height * 0.36), shape, shadow=False)
    else:
        d = _inward(y)
        box(name + "_Frame", origin, (x, y + d * 2, z), (width, 4, height), frame, shadow=False)
        box(name + "_Mat", origin, (x, y + d * 2.8, z), (width - 9, 4, height - 9), mat, shadow=False)
        if shape:
            box(name + "_Shape", origin, (x - width * 0.08, y + d * 3.4, z - height * 0.1), (width * 0.42, 4, height * 0.36), shape, shadow=False)


def door_detail(name, origin, centre, panel, knob):
    """Two raised panels and a knob on a door that hangs on a wall across X."""
    x, y, z = centre
    d = _inward(x)
    box(name + "_PanelTop", origin, (x + d * 3.5, y, z + 46), (3, 66, 84), panel, shadow=False)
    box(name + "_PanelLow", origin, (x + d * 3.5, y, z - 54), (3, 66, 76), panel, shadow=False)
    box(name + "_Knob", origin, (x + d * 6, y + 37, z - 6), (6, 6, 6), knob, mesh=SPHERE, shadow=False)


def no_column(actor, *more):
    """Tells the game not to raise a camera column over this piece (UACCombatSubsystem::OnWorldBeginPlay): a stair
    or a doorway he walks through, not furniture to stand behind."""
    actor.set_editor_property("tags", [unreal.Name("NoColumn")] + [unreal.Name(m) for m in more])
    return actor


def door_in_wall(name, origin, at, yaw, swing, fallback, tag=None):
    """A door hung in a 96 x 216 opening through a 30 cm wall (the room's doors= cut it). at: the middle of the
    opening in the wall's thickness; yaw: 0 when the leaf's side (the room it opens into) is +X, 180 for -X.
    swing: how far the leaf stands open, in degrees, into that room. The leaf is its own actor, hinged on the
    -Y jamb as seen with yaw 0, movable, tagged so the game can swing it (tag)."""
    frame = prop(name + "_Frame", origin, at, yaw, "DoorFrame", solid=False)
    if frame:
        no_column(frame)
    else:
        sgn = 1 if yaw == 0 else -1
        for dy, label in ((-53, "_Frame_L"), (53, "_Frame_R")):
            no_column(box(name + label, origin, (at[0] + sgn * 17, at[1] + dy, 112), (4, 10, 224), fallback))
        no_column(box(name + "_Frame_T", origin, (at[0] + sgn * 17, at[1], 221), (4, 116, 10), fallback))
    # the hinge: 2 cm in from the -Y jamb (+Y with yaw 180), the leaf's middle 12 cm in from the wall's middle
    c, s_ = (1, 0) if yaw == 0 else (-1, 0)
    hinge = (at[0] + c * 12, at[1] - c * 46, 0)
    leaf_yaw = yaw - swing if yaw == 0 else yaw - swing
    leaf = prop(name + "_Leaf", origin, hinge, leaf_yaw, "DoorLeaf")
    if not leaf:
        return frame
    leaf.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    no_column(leaf, *( [tag] if tag else []))
    return frame


def curtains(name, origin, centre, width, height, mat, rod):
    """A rod and two drawn-back curtains for a window on a wall across Y."""
    x, y, z = centre
    d = _inward(y)
    top = z + height / 2.0 + 14
    box(name + "_Rod", origin, (x, y + d * 7, top), (width + 96, 3, 3), rod, shadow=False)
    for side in (-1, 1):
        box(name + "_Curtain_%s" % ("L" if side < 0 else "R"), origin, (x + side * (width / 2.0 + 20), y + d * 7, top - (height + 44) / 2.0),
            (38, 6, height + 44), mat)


# ------------------------------------------------------------------------------------------------ start clean
if eal.does_asset_exist(MAP):
    current = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not current or current.get_path_name().split(".")[0] != MAP:
        levels.load_level(MAP)
    for a in actors.get_all_level_actors():
        if not isinstance(a, unreal.WorldSettings) and a.get_class().get_name() != "Brush":
            actors.destroy_actor(a)
else:
    levels.new_level(MAP)

# the palette: few colours, most of them dark
dark = paint("Dark", (0.035, 0.035, 0.04), 0.6)
black = paint("Black", (0.012, 0.012, 0.014), 0.7)
wood = paint("Wood", (0.16, 0.085, 0.045), 0.55)
wood_dark = paint("WoodDark", (0.06, 0.035, 0.022), 0.45)
floor_wood = paint("FloorWood", (0.11, 0.065, 0.04), 0.6)
linen = paint("Linen", (0.62, 0.58, 0.50), 0.9)
brass = paint("Brass", (0.86, 0.60, 0.26), 0.30, 1.0)
stone = paint("Stone", (0.20, 0.21, 0.24), 0.9)
stone_light = paint("StoneLight", (0.30, 0.31, 0.35), 0.9)
court_floor = paint("CourtFloor", (0.045, 0.05, 0.06), 0.16)   # polished: it holds the lamps and the shaft
kitchen_wall = paint("KitchenWall", (0.46, 0.34, 0.20), 0.95)
bedroom_wall = paint("BedroomWall", (0.27, 0.26, 0.30), 0.95)
rug = paint("Rug", (0.24, 0.045, 0.04), 0.95)
roof_tar = paint("RoofTar", (0.07, 0.075, 0.09), 0.27)   # after rain: the moon and the lamp streak across it
house_wall = paint("HouseWall", (0.34, 0.31, 0.27), 0.95)
ground = paint("Ground", (0.05, 0.055, 0.05), 0.95)
dream_red = paint("DreamRed", (0.20, 0.03, 0.03), 0.8)
practice_wall = paint("PracticeWall", (0.30, 0.29, 0.27), 0.9)
practice_floor = paint("PracticeFloor", (0.16, 0.15, 0.14), 0.7)
glow_warm = glow("Warm", (1.0, 0.72, 0.40), 22.0)
glow_cold = glow("Cold", (0.72, 0.84, 1.0), 9.0)
glow_night = glow("Night", (0.22, 0.36, 0.85), 2.2)
glow_city = glow("City", (1.0, 0.70, 0.36), 6.0)
glow_soft = glow("Soft", (1.0, 0.82, 0.58), 3.0)
mirror = paint("Mirror", (0.62, 0.65, 0.70), 0.04, 1.0)
wet = paint("Wet", (0.045, 0.05, 0.065), 0.035)   # standing water: glass-smooth, the colour of the tar under it (a metal mirror read as a black hole from above)
glow_red = glow("Red", (1.0, 0.10, 0.06), 10.0)
path_wet = paint("PathWet", (0.16, 0.17, 0.20), 0.22)
curtain = paint("Curtain", (0.13, 0.10, 0.09), 0.95)   # dark cloth: under the moon lamp a pale one burnt out

# ------------------------------------------------------------------------------------------------ the practice room (beat 0)
REH = (0.0, 0.0, 0.0)
room("Rehearsal", REH, 2200, 2200, 420, practice_wall, practice_floor, dark)
box("Rehearsal_Pillar_A", REH, (250, -520, 210), (70, 70, 420), dark)
box("Rehearsal_Pillar_B", REH, (-250, 520, 210), (70, 70, 420), dark)
lamp("Rehearsal_Lamp_Centre", REH, (0, 0, 360), 1600.0, (1.0, 0.86, 0.68), 1700.0)
lamp("Rehearsal_Lamp_Far", REH, (750, 600, 340), 900.0, (1.0, 0.80, 0.60))
lamp("Rehearsal_Lamp_Near", REH, (-750, -600, 340), 700.0, (0.72, 0.82, 1.0))
start = actors.spawn_actor_from_class(unreal.PlayerStart, V(REH, -600, 0, 100), unreal.Rotator(0, 0, 0))
start.set_actor_label("Start")
fighter("PracticePartner", "/Script/AsCharged.ACEnemy", REH, (450, 0), 180, unreal.ACBody.WIFE)

# ------------------------------------------------------------------------------------------------ the court: cold, tall, one shaft of light
COURT = (0.0, -9000.0, 0.0)
room("Court", COURT, 1800, 1400, 760, stone, court_floor, black)
for i in range(6):
    box("Court_Pilaster_%d" % i, COURT, (878, -600 + i * 240, 380), (44, 56, 760), stone_light)
box("Court_Canopy", COURT, (866, 0, 330), (24, 320, 400), wood_dark)
box("Court_CanopyTop", COURT, (850, 0, 540), (60, 360, 22), wood_dark)
window("Court_Window", COURT, (893, 0, 650), 150, 190, "x", glow_cold, black)
box("Court_Platform", COURT, (770, 0, 75), (260, 560, 150), wood_dark)
# Furniture is generated where it exists (prop: the second session, Nov 12 evening) and boxes where it does not.
# The bench (Tripo, Nov 13): three panelled sections side by side, each capped with the green-leather slab cut from
# judge_bench_top (wide in the middle, short at the ends). Sections stand 236.3 tall and the slab is 4 cm: the top stays at 240.3, where the papers, the
# sound block and the judge's resting hand are set (ACDirector::TickBench reads it from the block).
if prop("Court_BenchFront_C", COURT, (604, 0), 0, "CourtBenchFront"):
    for tag, py in (("L", 157), ("R", -157)):
        prop("Court_BenchFront_" + tag, COURT, (604, py), 0, "CourtBenchFront")
    prop("Court_BenchTop_C", COURT, (604, 0, 236.3), 0, "CourtBenchTopWide", solid=False)   # the menu sees this one only
    for tag, py in (("L", 177.5), ("R", -177.5)):
        prop("Court_BenchTop_" + tag, COURT, (604, py, 236.3), 0, "CourtBenchTop", solid=False)
elif not prop("Court_Bench", COURT, (604, 0), 0, "CourtBench"):
    box("Court_Bench", COURT, (610, 0, 112), (60, 440, 224), wood_dark)
    box("Court_BenchCap", COURT, (600, 0, 231), (92, 470, 14), wood)
    box("Court_BenchInlay", COURT, (578, 0, 120), (4, 300, 150), wood)
for tag, side in (("L", 1), ("R", -1)):
    # the clerks' writing desks: the writer's side toward the bench, the tall back to the dock
    if not prop("Court_Clerk_" + tag, COURT, (430, side * 350), 0, "ClerkDesk"):
        box("Court_Clerk_" + tag, COURT, (430, side * 350, 45), (120, 170, 90), wood_dark)
_dock = prop("Court_Dock", COURT, (-199, 0), 0, "CourtDock", solid=False)   # he stands inside it: no box round him
if _dock:
    _dock.set_editor_property("tags", [unreal.Name("CourtDock")])   # the game turns its import's collision off (it pushed him out)
else:
    box("Court_DockRail", COURT, (-130, 0, 52), (14, 170, 104), wood_dark)
    box("Court_DockSide_L", COURT, (-200, 85, 52), (150, 12, 104), wood_dark)
    box("Court_DockSide_R", COURT, (-200, -85, 52), (150, 12, 104), wood_dark)
    box("Court_DockCap", COURT, (-130, 0, 106), (22, 178, 6), wood)
for row in range(4):   # four rows, not three (his play, Nov 15 evening: the court "doesn't seem as big and packed anymore")
    for side in (-1, 1):
        tag = "%d_%s" % (row, "L" if side > 0 else "R")
        # three short pews to a row (Tripo, Nov 13; one stretched to 420 cm would be all ends), else the long one
        if prop("Court_Pew_%s_0" % tag, COURT, (-520 - row * 110, side * 290), 0, "CourtPewShort", solid=False):
            for i, py in ((1, 430), (2, 570)):
                prop("Court_Pew_%s_%d" % (tag, i), COURT, (-520 - row * 110, side * py), 0, "CourtPewShort", solid=False)
        elif not prop("Court_Pew_" + tag, COURT, (-520 - row * 110, side * 430), 0, "CourtPew", solid=False):
            box("Court_Gallery_" + tag, COURT, (-520 - row * 110, side * 430, 24), (56, 420, 48), wood_dark)
# The court is the frame of the whole film: it has to look like a place with power in it.
# Behind the judge's blank head, a brass ring: the only ornament, and it reads as a halo from the dock.
box("Court_Emblem_Ring", COURT, (851, 0, 338), (156, 156, 4), brass, rot=(90, 0, 0), mesh=CYLINDER, shadow=False)
box("Court_Emblem_Field", COURT, (848.4, 0, 338), (132, 132, 2), wood_dark, rot=(90, 0, 0), mesh=CYLINDER, shadow=False)
box("Court_Emblem_Bar", COURT, (846.5, 0, 338), (3, 9, 118), brass, shadow=False)
for side in (-1, 1):
    tag = "L" if side > 0 else "R"
    # two long banners, the red of the title cards' rule
    box("Court_Banner_%s" % tag, COURT, (872, side * 250, 410), (4, 74, 440), rug)
    box("Court_BannerRod_%s" % tag, COURT, (870, side * 250, 634), (5, 92, 5), brass, shadow=False)
    # a lamp at each end of the bench: the only warm light in the room
    if not prop("Court_BenchLampModel_%s" % tag, COURT, (600, side * 190, 240.3), 0, "BenchLamp", solid=False):   # green shade over the judge's side
        box("Court_BenchLampStem_%s" % tag, COURT, (600, side * 190, 252), (4, 4, 28), brass, shadow=False)
        box("Court_BenchLampShade_%s" % tag, COURT, (600, side * 190, 272), (20, 20, 15), glow_warm, mesh=SPHERE, shadow=False)
    lamp("Court_BenchLamp_%s" % tag, COURT, (590, side * 190, 262), 70.0, (1.0, 0.76, 0.46), 420.0, shadows=False)
    # panelling along the side walls, and tall windows above it
    box("Court_Wainscot_%s" % tag, COURT, (0, side * 696, 86), (1740, 6, 172), wood_dark)
    box("Court_WainscotCap_%s" % tag, COURT, (0, side * 694, 174), (1740, 10, 6), wood, shadow=False)
    for i in range(5):
        # arched windows in stone (Tripo, Nov 13), glazed both sides, standing in the wall's face from z 250
        if not prop("Court_SideWindow_%s_%d" % (tag, i), COURT, (-640 + i * 320, side * 690, 250), -90 * side, "CourtWindow", solid=False):
            window("Court_SideWindow_%s_%d" % (tag, i), COURT, (-640 + i * 320, side * 698, 440), 92, 340, "y", glow_night, black)
    # brass edges of the runner
    box("Court_RunnerEdge_%s" % tag, COURT, (215, side * 77, 1.0), (700, 4, 2), brass, shadow=False)
box("Court_Runner", COURT, (215, 0, 0.8), (700, 150, 1.6), rug)
box("Court_WainscotBack", COURT, (-896, 0, 86), (6, 1340, 172), wood_dark)
prop("Court_Doors", COURT, (-885, 0), 0, "CourtDoors", solid=False)   # the way in, behind the gallery's aisle
# the bar: a rail between the court and those who watch, open in the middle
for side in (-1, 1):
    tag = "L" if side > 0 else "R"
    if prop("Court_Rail_%s_0" % tag, COURT, (-390, side * 235), 0, "CourtBalustrade"):   # two lengths of turned balusters
        prop("Court_Rail_%s_1" % tag, COURT, (-390, side * 525), 0, "CourtBalustrade")
    elif not prop("Court_Rail_%s" % tag, COURT, (-390, side * 380), 0, "CourtRail"):
        box("Court_BarRail_%s" % tag, COURT, (-390, side * 380, 96), (10, 580, 8), wood)
        for i in range(6):
            box("Court_BarPost_%s_%d" % (tag, i), COURT, (-390, side * (100 + i * 110), 48), (7, 7, 96), wood_dark)
# a border let into the floor
for side in (-1, 1):
    box("Court_Inlay_Y_%s" % ("L" if side > 0 else "R"), COURT, (100, side * 520, 0.6), (1500, 10, 1.2), stone_light, shadow=False)
    box("Court_Inlay_X_%s" % ("F" if side > 0 else "B"), COURT, (100 + side * 750, 0, 0.6), (10, 1050, 1.2), stone_light, shadow=False)
# three lamps hung high down the middle
for i in range(3):
    x = -520 + i * 420
    if not prop("Court_Pendant_%d" % i, COURT, (x, 0, 590), 0, "CourtPendant", solid=False):   # brass ring of globes, chain to the ceiling
        box("Court_Pendant_%d" % i, COURT, (x, 0, 560), (64, 64, 8), glow_cold, mesh=CYLINDER, shadow=False)
        box("Court_PendantCord_%d" % i, COURT, (x, 0, 662), (1.5, 1.5, 196), black, shadow=False)
    lamp("Court_PendantLight_%d" % i, COURT, (x, 0, 540), 150.0, (0.66, 0.76, 1.0), 900.0, shadows=False)
spot("Court_Shaft", COURT, (840, 0, 690), (-230, 0, 40), 26000.0, (0.74, 0.84, 1.0), 26.0, 3200.0)
lamp("Court_Fill", COURT, (0, 0, 700), 420.0, (0.55, 0.65, 0.9), 2600.0, shadows=False)
lamp("Court_DockLamp", COURT, (-205, 0, 330), 620.0, (1.0, 0.84, 0.62), 620.0)
lamp("Court_GalleryRim", COURT, (-760, 0, 520), 240.0, (0.6, 0.7, 1.0), 1500.0)   # 340: the back's end read near (Nov 15 evening)
lamp("Court_JudgeFace", COURT, (500, 0, 330), 110.0, (0.9, 0.93, 1.0), 520.0, shadows=False)
kicker("Court_Kicker_Dock", COURT, (-235, 0, 330), 150.0, (0.80, 0.88, 1.0))
kicker("Court_Kicker_Judge", COURT, (640, 0, 480), 150.0, (0.86, 0.92, 1.0))
mark("Mark_Dock", COURT, (-205, 0), 0)
mark("Mark_Judge", COURT, (668, 0, 150), 180)
shot("Shot_CourtWide", COURT, (-860, -600, 245), (-205, 0, 150), 30.0)   # over the gallery's heads, on him as he stands (Nov 15 evening: "we don't see Clyde clearly enough")
shot("Shot_CourtBench", COURT, (-100, -150, 170), (668, 0, 272), 17.0)    # from the dock, up at the bench: a long lens
shot("Shot_CourtDock", COURT, (560, 330, 235), (-205, 0, 148), 30.0)   # lower, the gallery behind him (Nov 15 evening: the doors 6.8 m back made the room small)   # wider and aimed at his chest: with the bars his head was cut (his blind-play night)
# The game's menu is the top of the judge's bench, seen from above (a first sketch, Nov 12 night, after the human
# called the plain title menu "godawful" and asked for a UI in the court's own terms): three papers, the sound
# block, one lamp. The HUD writes on the papers; each carries a tag the game finds it by.
paper = paint("Paper", (0.80, 0.76, 0.66), 0.85)
for tag, py, turn in (("Menu_Begin", -40, 4), ("Menu_Settings", 0, -3), ("Menu_Leave", 38, 6)):
    sheet = box("Court_" + tag, COURT, (598, py, 240.9), (40, 28, 0.5), paper, rot=(0, turn, 0), shadow=False)
    sheet.set_editor_property("tags", [unreal.Name(tag)])
    sheet.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)   # the chosen sheet slides toward the reader
# what a judge keeps on the bench, clear of the papers (y -60 to 60), the sound block and his resting hand
for label, at, yaw, name in (("Court_CaseFiles", (604, 118, 240.3), 8, "CaseFiles"),
                             ("Court_Inkwell", (596, -98, 240.3), -15, "Inkwell"),
                             ("Court_Stamp", (614, -140, 240.3), 0, "Stamp")):
    prop(label, COURT, at, yaw, name, solid=False)
block = box("Court_SoundBlock", COURT, (638, -100, 243.3), (17, 17, 5), wood, mesh=CYLINDER)   # the game slides it under the gavel as it lands
block.set_editor_property("tags", [unreal.Name("SoundBlock")])
block.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
menu_light = spot("Court_MenuLamp", COURT, (560, 10, 330), (600, 0, 240), 55.0, (1.0, 0.84, 0.62), 34.0, 400.0)
shot("Shot_Menu", COURT, (522, 0, 366), (612, 0, 240), 70.0)
judge = fighter("Judge", "/Script/AsCharged.ACExtra", COURT, (668, 0), 180, unreal.ACBody.JUDGE, "Judge")
judge.set_actor_location(V(COURT, 668, 0, 150 + 92), False, True)
judge.set_editor_property("StartPose", "Preside")
judge.set_editor_property("RightHeld", unreal.ACHeld.GAVEL)
for row in range(4):
    for side in (-1, 1):
        for seat in range(6):
            # the front row: the human's two elders, alternating (Nov 13); the rows behind stay faceless
            who = (unreal.ACBody.ELDER_MAN if (seat + (side > 0)) % 2 else unreal.ACBody.ELDER_WOMAN) if row == 0 else unreal.ACBody.FACELESS
            # his play, Nov 15 evening: first "all the court attendees are facing left" (they faced the aisle), then, all on the
            # dock, "worse, staring at Clyde ... just have them staring at the judge or some of them looking at Clyde": two in
            # three face the bench, one in three the dock, each a few degrees their own way
            gx, gy = -520 - row * 110 + 45, side * (250 + seat * 70)
            tx = -205.0 if (row * 5 + seat * 3 + (side > 0)) % 3 == 0 else 668.0
            look = max(-40.0, min(40.0, math.degrees(math.atan2(-gy, tx - gx)))) + ((row * 7 + seat * 11) % 9 - 4)
            watcher = fighter("Gallery_%d_%s_%d" % (row, "L" if side > 0 else "R", seat), "/Script/AsCharged.ACExtra", COURT,
                              (gx, gy), look, who)
            watcher.set_editor_property("StartPose", "Watch")

# ------------------------------------------------------------------------------------------------ the house: kitchen, hall, stair, landing, bedroom
# One house (claude-house, Nov 13 evening, Blender by script: Handoff/house/INSTALL.md and house_placement.json), so he
# walks from the kitchen up the stair to the bedroom door and opens it himself (his "I wanna open the door, go up the
# stairs into a room"). The kitchen and the bedroom keep their inside sizes and door places, so every mark, prop and
# lamp below keeps its numbers: KIT and BED are the house's origin plus the offsets in the placement list. Without the
# imported pieces (import_assets.py --only house) the two rooms stand apart as before.
import json as _json
import os as _os
HOUSE = (-8550.0, -750.0, 0.0)
_HOUSE_JSON = _os.path.join(unreal.Paths.project_dir(), "..", "Handoff", "house", "house_placement.json")
HOUSE_IN = eal.does_asset_exist("/Game/Props/House/SM_House_Bed_Floor/StaticMeshes/SM_House_Bed_Floor") and _os.path.exists(_HOUSE_JSON)
HOUSE_PLAN = _json.load(open(_HOUSE_JSON, encoding="utf-8")) if HOUSE_IN else {}
HOUSE_GLOWS = {}


def house_mesh(name):
    return eal.load_asset("/Game/Props/House/SM_House_%s/StaticMeshes/SM_House_%s" % (name, name))


def house_piece(name, at=(0.0, 0.0, 0.0), yaw=0.0, label=None, solid=True):
    """One of the house's pieces at the house origin (or its own place), walls lifted out for the camera like room()'s,
    every face solid (complex as simple: a wall with a door hole must not be one box)."""
    mesh = house_mesh(name)
    setup = mesh.get_editor_property("body_setup")
    if solid:
        if setup and setup.get_editor_property("collision_trace_flag") != unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE:
            setup.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            eal.save_loaded_asset(mesh)
    else:
        # nothing to stand on or bump into: the importer's hull goes (the hall's glass hull filled the stairwell and
        # stopped him half way up; an actor's own collision switch does not survive the level's load)
        meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        changed = False
        if meshes.get_simple_collision_count(mesh) > 0:
            meshes.remove_collisions(mesh)
            changed = True
        if setup and setup.get_editor_property("collision_trace_flag") != unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX:
            setup.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
            changed = True
        if changed:
            eal.save_loaded_asset(mesh)
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(HOUSE, at[0], at[1], at[2]), unreal.Rotator(0, 0, 0))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_label(label or "House_" + name)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    if not solid:   # as the sky does it: the profile is what the level keeps
        comp.set_editor_property("use_default_collision", False)
        comp.set_collision_profile_name("NoCollision")
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    # the glow surfaces through the game's own glow material: the film's exposure eats a weak one (powers: INSTALL.md)
    for i, slot in enumerate(comp.get_material_slot_names()):
        tone = HOUSE_GLOWS.get(str(slot))
        if tone:
            comp.set_material(i, tone)
    if name.endswith(("_S", "_N", "_E", "_W", "_Lid", "_Fireplace")):   # the chimney breast stops the camera like a wall (his note 25)
        cut_away(actor)
    elif not name.endswith("_Floor") and name != "Landing":   # the landing is a floor: the camera must not drop through it
        no_column(actor, *(["Trim"] if name.endswith("_Trim") else []))   # a story shot lifts the trim with its wall   # trim, stair, glass, curtains, landing: the camera passes, no column (ACCombatSubsystem)
    # the shoulder camera passes through every piece of the house (the hall is 1.6 m wide by the stair: its trim, the
    # landing and the door leaves pulled the camera into his head, Nov 13 night); the walls, lids, floors, landing and
    # chimney breast stop it (his notes 21 and 25: it clipped through them)
    if not name.endswith(("_S", "_N", "_E", "_W", "_Lid", "_Fireplace", "_Floor", "Landing")):
        comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
    return actor


if HOUSE_IN:
    _g = HOUSE_PLAN["glow_materials"]
    HOUSE_GLOWS = {"NeonRed": glow("NeonRed", _g["NeonRed"], 40.0), "NeonCyan": glow("NeonCyan", _g["NeonCyan"], 40.0),
                   "NeonAmber": glow("NeonAmber", _g["NeonAmber"], 34.0), "WinLit": glow("WinLit", _g["WinLit"], 8.0),
                   "Shade": glow("Shade", _g["Shade"], 8.0)}
    # His note (Nov 13-14): the house reads too real beside the figures; matched by paint, not new models. One flat
    # paint per surface in its average colour (Handoff/house/house_tones.json, read from the pieces' own pictures);
    # the game swaps them in at play with ac.HousePaint 1 (ACCombatSubsystem), so the painted pictures stay to compare.
    _tones_path = _os.path.join(unreal.Paths.project_dir(), "..", "Handoff", "house", "house_tones.json")
    if _os.path.exists(_tones_path):
        for _slot, _rgb in _json.load(open(_tones_path, encoding="utf-8")).items():
            if _slot not in HOUSE_GLOWS:
                paint("HouseFlat_" + _slot, tuple(c * 0.6 for c in _rgb), 0.9)   # the averages read washed out flat: 60%
    for _name, _p in HOUSE_PLAN["pieces"].items():
        if _name == "DoorLeaf" or _name.startswith("Sign_PictureHouse"):
            continue
        house_piece(_name, tuple(_p["at"]), _p["yaw"],
                    # the stair's steps are for the eye: he walks the unseen ramp below, held by the unseen rail
                    solid=not _name.endswith(("Glass", "Curtains", "Life", "Rug")) and not _name.startswith(("Sign_", "Backdrop", "Stair")))
    # A2 (his note 25, the night through the bedroom's windows; Nov 15): the hotel across the yard is seen only through
    # glass, and in its own dark paint at the film's exposure it was a void with a sign and two windows floating in it (a
    # 30 000 cd lamp on it barely drew its frames). Painted as a theatre's backcloth is: its brick, stone, frames and yard
    # carry a dim moonlit light of their own; its lit windows and its sign keep theirs.
    for _a in actors.get_all_level_actors():
        if _a.get_actor_label() == "House_Backdrop_Hotel":
            _c = _a.static_mesh_component
            _night = {"Brick": glow("Backdrop_Brick", (0.30, 0.17, 0.14), 3.2), "Marble": glow("Backdrop_Stone", (0.40, 0.42, 0.48), 2.6),
                      "Paint": glow("Backdrop_Paint", (0.26, 0.28, 0.34), 2.4), "Yard": glow("Backdrop_Yard", (0.09, 0.10, 0.13), 2.0)}
            for _i, _slot in enumerate(_c.get_material_slot_names()):
                if str(_slot) in _night:
                    _c.set_material(_i, _night[str(_slot)])
    # the doors: the front shut, the kitchen's standing open into the kitchen, the bedroom's shut until he opens it
    _d = HOUSE_PLAN["doors"]
    # Nov 14 evening, his note: "I don't wanna be able to leave the kitchen until the dialogue finishes, only then I should be
    # able to open the door": the kitchen's door is shut now; the film opens it on F once the scene is said
    for _key, _open in (("front", 0.0), ("kitchen", 0.0), ("bedroom", 0.0), ("front_room", 0.0)):
        _leaf = house_piece("DoorLeaf", tuple(_d[_key]["hinge"]), _d[_key]["closed_yaw"] + _open, label="House_Door_" + _key)
        if _key in ("front", "front_room"):   # shut for good: they stop the camera like a wall (it left by the front door)
            _leaf.set_editor_property("tags", [])
        else:
            no_column(_leaf, *(["BedroomDoorLeaf"] if _key == "bedroom" else (["KitchenDoorLeaf"] if _key == "kitchen" else [])))
        if _key in ("bedroom", "kitchen"):
            _leaf.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    # the stair's unseen ramp (the steps are for the eye), a rail along the balustrade and the landing's open edge
    # the kitchen's own way in from the street, shut behind him (his note, Nov 14 evening: "Clyde needs some way to come
    # into the kitchen"): in the west wall at his first mark (KIT -440, -40 is the house's -890, 710)
    _entry = house_piece("DoorLeaf", (-884.0, 660.0, 0.0), 90.0, label="House_Door_kitchen_entry")
    _entry.set_editor_property("tags", [])
    _r = HOUSE_PLAN["walk"]["stair_ramp"]
    _f, _t = _r["from"], _r["to"]
    _run, _rise = _f[1] - _t[1], _t[2] - _f[2]
    _len = math.hypot(_run, _rise)
    _ramp = box("House_StairRamp", HOUSE, ((_f[0] + _t[0]) / 2.0, (_f[1] + _t[1]) / 2.0, (_f[2] + _t[2]) / 2.0 + 2.0),
                (_r["width"], _len, 4), dark, rot=(0, 0, math.degrees(math.atan2(_rise, _run))))
    _ramp.set_actor_hidden_in_game(True)
    no_column(_ramp)
    for _label, _c, _sz in (("House_StairRail", (160, 520, 240), (6, 530, 480)), ("House_LandingEdge", (80, 262, 420), (160, 6, 100)),
                            ("House_HallStop", (75, 515, 120), (170, 10, 240))):   # his play, Nov 15 evening: not behind the stairs, nothing past the kitchen
        _b = box(_label, HOUSE, _c, _sz, dark)
        _b.set_actor_hidden_in_game(True)
        _b.static_mesh_component.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
        no_column(_b)
    # the small things (generated, Handoff/props/manifest_generated_house_clutter.json)
    for _name, _c in HOUSE_PLAN["clutter"].items():
        _solid = _name in ("LongcaseClock", "HallTable", "Aspidistra")
        _a = prop("House_" + _name, HOUSE, tuple(_c["at"]), _c["yaw"], _name, solid=_solid)
        if _a:
            _a.static_mesh_component.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
        if _a and _name == "LongcaseClock":   # the director ticks it (idea 70)
            _a.set_editor_property("tags", list(_a.tags) + [unreal.Name("House_LongcaseClock")])
        if _a and not _solid:   # slippers and books do not trip him
            _a.static_mesh_component.set_editor_property("use_default_collision", False)
            _a.static_mesh_component.set_collision_profile_name("NoCollision")
    # the walk up, for the director and the test hand
    _w = HOUSE_PLAN["walk"]
    mark("Mark_HomeHall", HOUSE, tuple(_w["kitchen_door_hall_side"]), 90)
    # Nov 15, his play: "got to open the door and make my way to the kitchen": he comes in here from the street, facing
    # down the hall to the kitchen's door (front_door_inside to kitchen_door_hall_side: about -98 degrees)
    mark("Mark_HomeFront", HOUSE, tuple(_w["front_door_inside"]), -98)
    mark("Mark_HomeStairFoot", HOUSE, tuple(_w["stair_foot"]), -90)
    mark("Mark_HomeStairTop", HOUSE, tuple(_w["stair_top"]), -90)
    mark("Mark_HomeBedroomDoor", HOUSE, tuple(_w["bedroom_door_landing_side"]), 0)
    # idea 76 (his yes, Nov 14 22:25): her plate, on the landing beside the bedroom door, out of the door's swing; the director
    # shows it (and its steam) from when she is in the room
    _bd = _w["bedroom_door_landing_side"]
    _pl = prop("Landing_Plate", HOUSE, (_bd[0] - 25, _bd[1] + 70, (_bd[2] if len(_bd) > 2 else 0) + 1), 15, "KitchenPlate", solid=False)
    if _pl:
        _pl.set_editor_property("tags", list(_pl.tags) + [unreal.Name("LandingPlate")])
    # the hall's own light: a warm lantern over the stair foot, a cold spill at the landing window
    # his note 20 (Nov 13 night: "the house is too dark"): the hall, the landing and both rooms roughly doubled, and a warm
    # light on the landing so the way to the bedroom door reads
    lamp("House_HallLantern", HOUSE, (160, 820, 300), 620.0, (1.0, 0.74, 0.44), 950.0)
    lamp("House_HallFill", HOUSE, (160, 400, 300), 260.0, (1.0, 0.80, 0.58), 800.0, shadows=False)
    lamp("House_LandingLamp", HOUSE, (160, 260, 640), 420.0, (1.0, 0.76, 0.50), 760.0)
    lamp("House_LandingSpill", HOUSE, (160, 120, 640), 200.0, (0.55, 0.66, 1.0), 600.0, shadows=False)
    # the hotel's sign through the windows (the light as framed in Blender) and the sky round it all
    for _i, _l in enumerate(HOUSE_PLAN["lights_as_framed_in_blender"]):
        if "cone_deg" in _l:
            spot("House_Neon_%d" % _i, HOUSE, tuple(_l["from"]), tuple(_l["aim"]), 900.0 if _i == 0 else 500.0, (1.0, 0.06, 0.22), _l["cone_deg"], 4000.0)

# ------------------------------------------------------------------------------------------------ the kitchen: amber, one lamp over the table
KIT = (HOUSE[0] - 450.0, HOUSE[1] + 750.0, 0.0) if HOUSE_IN else (-9000.0, 0.0, 0.0)
if not HOUSE_IN:
    room("Kitchen", KIT, 860, 620, 290, kitchen_wall, floor_wood, wood_dark, doors=[("PX", -150, 96, 216)])   # the far door: the stairs
# Tripo pieces (Codex, Nov 13) first, then the Rodin ones of Nov 12, then boxes.
if not (prop("Kitchen_Table", KIT, (40, 0), 0, "KitchenTableT") or prop("Kitchen_Table", KIT, (40, 0), 0, "KitchenTable")):
    table("Kitchen_Table", KIT, (40, 0), (190, 95, 76), wood, wood_dark)
for tag, at, yaw in (("A", (40, 80), -90), ("B", (40, -80), 90), ("C", (-80, 0), 0)):
    if not (prop("Kitchen_Chair_" + tag, KIT, at, yaw, "KitchenChairT") or prop("Kitchen_Chair_" + tag, KIT, at, yaw, "KitchenChair")):
        chair("Kitchen_Chair_" + tag, KIT, at, yaw, wood_dark)
TABLE_TOP = 77.0
for i, (px, py) in enumerate([(0, 22), (80, -20), (-20, -24)]):
    # the small things are modelled by script in Blender (make_kitchen_smalls.py): no generator made them
    if not prop("Kitchen_Plate_%d" % i, KIT, (40 + px, py, TABLE_TOP), 0, "KitchenPlate", solid=False):
        box("Kitchen_Plate_%d" % i, KIT, (40 + px, py, 77.5), (22, 22, 2), linen, mesh=CYLINDER)
if not prop("Kitchen_Pot", KIT, (60, 4, TABLE_TOP), 20, "KitchenPot", solid=False):   # "Sit, it is still warm"
    box("Kitchen_Pot", KIT, (60, 4, 84), (26, 26, 14), dark, mesh=CYLINDER)
# one run of cupboards along the +Y wall: the sink run (sink at its -X end) and the same run with its sink cut off
sink = prop("Kitchen_Sink", KIT, (-205, 278), 0, "KitchenCupboardsSink")
counter = sink and prop("Kitchen_Counter", KIT, (7.5, 282), 0, "KitchenCupboardsPlain")
if not (sink and counter):
    counter = prop("Kitchen_Counter", KIT, (-55, 281), 0, "KitchenCounter")
    sink = prop("Kitchen_Sink", KIT, (-270, 281), 0, "KitchenSink")
if not (counter and sink):
    box("Kitchen_Counter", KIT, (-120, 282, 45), (420, 56, 90), wood)
    box("Kitchen_CounterTop", KIT, (-120, 280, 92), (430, 62, 5), wood_dark)
if not prop("Kitchen_Stove", KIT, (230, 277), 0, "KitchenRange"):   # cream and black enamel range, oven door to the room
    # (a glow pane over the range's own oven glass read as a flat white card: the range keeps its dark glass)
    if not prop("Kitchen_Stove", KIT, (230, 282), 0, "KitchenStove"):
        box("Kitchen_Stove", KIT, (230, 282, 46), (90, 56, 92), black)
    box("Kitchen_StoveGlow", KIT, (230, 252, 50), (50, 3, 22), glow_warm, shadow=False)
# a pot on the stove, for what she is stirring (his second play: "nothing on the stove")
_pot = prop("Kitchen_StovePot", KIT, (214, 258, 77), 25, "KitchenPot", solid=False)   # on the grates: traced at 70-77 under it (at 89 it hung 12 cm above, Nov 14 evening)
if _pot:   # the director finds it by tag for its steam and simmer (untagged, neither ever ran: found Nov 14 evening)
    _pot.set_editor_property("tags", list(_pot.tags) + [unreal.Name("Kitchen_StovePot")])
box("Kitchen_Burner", KIT, (214, 258, 76.4), (24, 24, 0.8), glow_warm, mesh=CYLINDER, shadow=False)   # the flame under it
box("Kitchen_Shelf", KIT, (-120, 298, 180), (360, 22, 5), wood_dark)
for i in range(7):
    # stoneware crocks and painted tins on the shelf, three heights
    if prop("Kitchen_Jar_%d" % i, KIT, (-270 + i * 50, 296, 182.5), 15 * i, "KitchenCrock" if i % 2 else "KitchenTin", solid=False,
            scale=(1, 1, (22 + (i % 3) * 6) / 28.0)):
        continue
    box("Kitchen_Jar_%d" % i, KIT, (-270 + i * 50, 296, 194 + (i % 3) * 3), (14, 14, 22 + (i % 3) * 6), linen if i % 2 else brass, mesh=CYLINDER)
if not HOUSE_IN:
    window("Kitchen_Window", KIT, (-150, -309, 165), 150, 110, "y", glow_night, wood_dark)
# The far door is a real opening now (Nov 13, the human: the cut to the bedroom was abrupt, he means to walk up and
# open the door himself). Its leaf stands open into the kitchen, so the lit stair shows through it from the table.
kitchen_door = None if HOUSE_IN else door_in_wall("Kitchen_StairDoor", KIT, (445, -150), 180, 100, wood_dark)
if prop("Kitchen_Shade", KIT, (40, 0, 197), 0, "KitchenPendant", solid=False) or prop("Kitchen_Shade", KIT, (40, 0, 197), 0, "KitchenLamp", solid=False):
    box("Kitchen_Bulb", KIT, (40, 0, 203), (16, 16, 12), glow_warm, mesh=SPHERE, shadow=False)   # the generated shade does not glow: its bulb does
else:
    box("Kitchen_Shade", KIT, (40, 0, 212), (46, 46, 30), glow_warm, mesh=SPHERE, shadow=False)
    box("Kitchen_Cord", KIT, (40, 0, 258), (1.5, 1.5, 64), black, shadow=False)
# Nov 15, his note 19 ("the stairs section looks much prettier and better lit than kitchen"): the bare 1350 cd point lit
# every wall alike and the orange paper sent it round the room: a day-lit box. A shaded pendant throws its light down:
# a pool on the table and the floor round it, the upper walls and ceiling falling off into the dark, as the hall's lantern.
spot("Kitchen_Lamp", KIT, (40, 0, 186), (40, 0, 0), 1900.0, (1.0, 0.78, 0.48), 62.0, 950.0)
lamp("Kitchen_LampSpill", KIT, (40, 0, 200), 160.0, (1.0, 0.76, 0.46), 700.0, shadows=False)   # what the shade lets past
lamp("Kitchen_Fill", KIT, (-200, 0, 280), 45.0, (1.0, 0.82, 0.62), 900.0, shadows=False)   # was 300: it flattened the room (his note 19: the stair's light is prettier)
# his note 15 (the window's light): the moon comes in at the window, the sash's shadow across the floor and the table's
# end, and the air in its path is seen (the light pass's L2). The window is in the south wall at (-150, -320), 130 cm square.
# (from the yard, 10 m out, it lit nothing inside: the hotel's backdrop starts at the house. Just inside the glass, aimed
# down into the room; the tree and the rain are the light function's, so the sash need not cast them.)
# Nov 15, his play: "pretty but a bit much ... you would only see that if there's no other light source in the
# kitchen": the moon at half (5000 cd before), so the sash and the branches lie under the pendant's pool, not over it.
_moon = spot("Kitchen_Moonlight", KIT, (-150, -295, 228), (-150, 260, 0), 2500.0, (0.55, 0.68, 1.0), 30.0, 900.0)
_mc = _moon.get_component_by_class(unreal.LocalLightComponent)
_mc.set_editor_property("light_function_material", MOON_LIGHT)   # L3: branches swaying, rain on the pane (ac.MoonMotion 0: none)
_mc.set_editor_property("light_function_scale", unreal.Vector(160.0, 160.0, 160.0))
_moon.set_editor_property("tags", [unreal.Name("MoonMotion")])
_dust = actors.spawn_actor_from_class(unreal.NiagaraActor, V(KIT, -150, -120, 120), unreal.Rotator(0, 0, 0))   # L2: dust in the shaft
_dust.set_actor_label("Kitchen_Dust")
_dust.get_component_by_class(unreal.NiagaraComponent).set_asset(eal.load_asset("/Game/FX/NS_Dust"))
_dust.set_editor_property("tags", [unreal.Name("MoonDust")])
lamp("Kitchen_StoveLight", KIT, (230, 230, 110), 150.0, (1.0, 0.52, 0.22), 420.0, shadows=False)
_kn = lamp("Kitchen_Night", KIT, (-150, -260, 170), 90.0, (0.4, 0.55, 1.0), 520.0, shadows=False)
_kn.point_light_component.set_editor_property("source_radius", 0.0)   # no glowing ball in the room (his play, Nov 15 evening)
_kn.point_light_component.set_editor_property("volumetric_scattering_intensity", 0.0)
# A home is in its small things: this is the minute the film asks the player to lose.
if not HOUSE_IN:
    skirting("Kitchen", KIT, 860, 620, wood_dark)
if not prop("Kitchen_Rug", KIT, (40, 0), 0, "RugKitchen", solid=False):
    box("Kitchen_Rug", KIT, (40, 0, 1), (330, 230, 2), rug)
if not prop("Kitchen_Hooks", KIT, (430, 20, 172), 0, "KitchenHookRail", solid=False):   # his coat and her scarf, hung by cloth simulation
    box("Kitchen_Hooks", KIT, (427, 20, 172), (5, 110, 7), wood_dark, shadow=False)
    box("Kitchen_Coat", KIT, (421, -8, 122), (12, 46, 96), dark)
    box("Kitchen_Scarf", KIT, (423, 50, 140), (8, 14, 62), rug)
picture("Kitchen_Picture_A", KIT, (430, 190, 165), 72, 54, "x", wood_dark, linen, brass)
_clock = prop("Kitchen_Clock", KIT, (430, -150, 270), 0, "KitchenClock", solid=False)
if _clock:
    # its second hand, stepped by the director once a second; the face is at x 425, the hand's foot 1.5 cm past the pivot
    _clock.set_editor_property("tags", list(_clock.tags) + [unreal.Name("Kitchen_Clock")])
    _sec = box("Kitchen_ClockSecond", KIT, (424.6, -150, 275), (0.4, 0.8, 13), black, shadow=False)
    _sec.set_editor_property("tags", [unreal.Name("Kitchen_ClockSecond")])
    _sec.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    _sec.static_mesh_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
else:
    box("Kitchen_Clock", KIT, (427, -150, 256), (30, 30, 4), linen, rot=(90, 0, 0), mesh=CYLINDER, shadow=False)
    box("Kitchen_ClockRim", KIT, (428.5, -150, 256), (34, 34, 2), wood_dark, rot=(90, 0, 0), mesh=CYLINDER, shadow=False)
    box("Kitchen_ClockHand_A", KIT, (424.5, -150, 261), (1.5, 1.5, 11), black, shadow=False)
    box("Kitchen_ClockHand_B", KIT, (424.5, -146, 256), (1.5, 9, 1.5), black, shadow=False)
if not prop("Kitchen_Dresser", KIT, (-407, 150), 0, "KitchenDresser"):   # a dresser with the plates on show, else the low sideboard
    box("Kitchen_Sideboard", KIT, (-408, 150, 42), (40, 150, 84), wood)
    box("Kitchen_SideboardTop", KIT, (-407, 150, 86), (46, 156, 4), wood_dark)
    box("Kitchen_Vase", KIT, (-408, 104, 101), (13, 13, 26), brass, mesh=CYLINDER)
    box("Kitchen_Bowl", KIT, (-408, 180, 92), (26, 26, 8), linen, mesh=CYLINDER)
    picture("Kitchen_Picture_B", KIT, (-430, 150, 172), 92, 62, "x", wood_dark, linen, rug)
picture("Kitchen_Picture_C", KIT, (-430, -150, 165), 44, 58, "x", wood_dark, linen, dark)
if not HOUSE_IN:
    curtains("Kitchen_Window", KIT, (-150, -309, 165), 150, 110, curtain, wood_dark)
picture("Kitchen_Picture_D", KIT, (170, -310, 165), 56, 72, "y", wood_dark, linen, dark)
picture("Kitchen_Picture_E", KIT, (255, -310, 150), 36, 36, "y", wood_dark, linen, brass)
for i, (kx, ky) in enumerate([(-300, -40), (-60, 150), (170, 190), (330, -140)]):
    kicker("Kitchen_Kicker_%d" % i, KIT, (kx, ky, 275), 70.0, (1.0, 0.84, 0.62))
mark("Mark_HomeEnter", KIT, (-330, -40), 0)
mark("Mark_HomeTable", KIT, (40, 0), 0)
# Nov 14, his note 17: she cooks at the stove, he leans on the back wall; from the door they no longer stand one
# behind the other (frames: devlog/look/nov14_day/kitchen_sheet.png)
mark("Mark_HomeWife", KIT, (220, 230), 90)   # at the hob, her hands over the pot (at 200 she stirred the air: frame, Nov 14 evening)
mark("Mark_HomeBrother", KIT, (60, 236), -90)
mark("Mark_HomeStairs", KIT, (370, -150), 0)

# ------------------------------------------------------------------------------------------------ the bedroom: a lamp against a window
# Thirteen metres by nine since the evening of Nov 12 (it was nine by seven: "The room in which the fight takes place
# is exceedingly small", the human, after playing it). The bed's corner is as it was; the rest of the floor is room
# to move, with a few things to stand behind when someone is shooting from the door. Furniture is generated where
# it exists (prop) and the first day's boxes where it does not.
BED = (HOUSE[0] + 990.0, HOUSE[1] + 280.0, 370.0) if HOUSE_IN else (9000.0, 0.0, 0.0)
BHX, BHY = 650, 450   # half the room, in cm: walls at x = -650 and 650, y = -450 and 450
if not HOUSE_IN:
    room("Bedroom", BED, 2 * BHX, 2 * BHY, 300, bedroom_wall, floor_wood, black)
# Tripo pieces (Codex, Nov 13) first, then the Rodin ones of Nov 12, then boxes; fronts as the Nov 12 pieces had them.
if not (prop("Bedroom_Bed", BED, (BHX - 175, -BHY + 110), 0, "BedT") or prop("Bedroom_Bed", BED, (BHX - 175, -BHY + 110), 0, "Bed")):
    box("Bedroom_BedFrame", BED, (BHX - 180, -BHY + 110, 22), (214, 164, 44), wood_dark)
    box("Bedroom_Mattress", BED, (BHX - 182, -BHY + 110, 51), (204, 154, 16), linen)
    box("Bedroom_Pillow", BED, (BHX - 105, -BHY + 110, 65), (40, 112, 12), linen)
    box("Bedroom_Headboard", BED, (BHX - 68, -BHY + 110, 84), (10, 164, 120), wood_dark)
    box("Bedroom_Blanket", BED, (BHX - 222, -BHY + 110, 60), (124, 158, 6), rug)
if not (prop("Bedroom_Wardrobe", BED, (-250, -BHY + 31), 0, "WardrobeT") or prop("Bedroom_Wardrobe", BED, (-250, -BHY + 32), 0, "Wardrobe")):
    box("Bedroom_Wardrobe", BED, (-250, -BHY + 32, 108), (150, 58, 216), wood_dark)
if not (prop("Bedroom_Nightstand", BED, (BHX - 30, -BHY + 230), 0, "NightstandLamp") or prop("Bedroom_Nightstand", BED, (BHX - 40, -BHY + 230), 0, "Nightstand")):
    box("Bedroom_Nightstand", BED, (BHX - 40, -BHY + 230, 30), (48, 48, 60), wood_dark)
    box("Bedroom_Shade", BED, (BHX - 40, -BHY + 230, 86), (26, 26, 26), glow_warm, mesh=CYLINDER, shadow=False)
if not HOUSE_IN and not prop("Bedroom_Rug", BED, (0, 20), 0, "RugBedroom", solid=False):   # a worn wool rug, drawn by script
    box("Bedroom_Rug", BED, (0, 20, 1), (430, 290, 2), rug)
if HOUSE_IN:
    pass
elif prop("Bedroom_Window", BED, (-40, -BHY, 172), -90, "BedroomWindow", solid=False):   # a painted sash window, six over six
    box("Bedroom_Window_Pane", BED, (-40, -BHY + 1, 172), (150, 2, 150), glow_night, shadow=False)   # the night behind its panes
else:
    window("Bedroom_Window", BED, (-40, -BHY + 11, 172), 150, 150, "y", glow_night, wood_dark)
bedroom_door = True if HOUSE_IN else prop("Bedroom_Door", BED, (-BHX, -150), 180, "BedroomDoor", solid=False)   # four panels, painted architrave
if not bedroom_door:
    box("Bedroom_Door", BED, (-BHX + 3, -150, 108), (6, 96, 216), black)
    box("Bedroom_DoorFrame_L", BED, (-BHX + 5, -202, 112), (10, 8, 224), wood_dark)
    box("Bedroom_DoorFrame_R", BED, (-BHX + 5, -98, 112), (10, 8, 224), wood_dark)
    box("Bedroom_DoorFrame_T", BED, (-BHX + 5, -150, 222), (10, 112, 8), wood_dark)
# (Bedroom_Rack, a bare plank on the wall by the window, read as nothing and is gone, Nov 13)
lamp("Bedroom_Lamp", BED, (BHX - 50, -BHY + 230, 100), 900.0, (1.0, 0.76, 0.46), 1000.0)   # was 520 (his note 20)
# (Bedroom_Moon, a 300 cd ball of light 70 cm inside the window, went on his play of Nov 15 evening: "the moonlight light
# source is painfully obvious ... it's inside the house")
# the light pass, L2 (his word, Nov 15): the moon comes in at the window as a shaft the air shows, the sash across the
# floor (the house's window is at (90, -460, 172) in the room's terms; the light stands in the yard, short of the hotel)
# (his play, Nov 15 evening: its apex stood 15 cm inside the wall between the windows and glowed there as a ball of light;
# now it stands in the yard outside the left window, high, and comes in through the glass)
_moon = spot("Bedroom_Moonlight", BED, (-40, -540, 330), (-40, 200, 0), 5000.0, (0.55, 0.68, 1.0), 30.0, 1100.0)
_mc = _moon.get_component_by_class(unreal.LocalLightComponent)
_mc.set_editor_property("light_function_material", MOON_LIGHT)   # L3: branches swaying, rain on the pane (ac.MoonMotion 0: none)
_mc.set_editor_property("light_function_scale", unreal.Vector(160.0, 160.0, 160.0))
_mc.set_editor_property("volumetric_scattering_intensity", 0.7)   # its apex inside the wall glowed in the room's air (was 2)
_moon.set_editor_property("tags", [unreal.Name("MoonMotion")])
# His play, Nov 15 evening: "I see a beautiful tree shadow in my house, yet I don't see said tree if I look outside the
# window": the branches were the moon's light function only. The trees stand in the yard now, outside the bedroom's
# window and the kitchen's, where the shadows come from.
if HOUSE_IN:
    prop("House_YardTree", HOUSE, (950, -650), 20, "WinterTree", solid=False, scale=(1.4, 1.4, 1.4))
    prop("House_YardTree2", HOUSE, (-600, 60), -40, "WinterTree", solid=False)
_dust = actors.spawn_actor_from_class(unreal.NiagaraActor, V(BED, 90, -260, 130), unreal.Rotator(0, 0, 0))   # L2: dust in the shaft
_dust.set_actor_label("Bedroom_Dust")
_dust.get_component_by_class(unreal.NiagaraComponent).set_asset(eal.load_asset("/Game/FX/NS_Dust"))
_dust.set_editor_property("tags", [unreal.Name("MoonDust")])
mark("Mark_BedroomWindow", BED, (-40, -BHY + 10, 172), 90)   # where the street is heard from: drips, a passing car
# The soft top light used to be a bare point just under the lid and burnt a white patch into it.
# Now it is a ceiling light that can be seen, shining down: no patch, and a rim on heads and shoulders.
if not HOUSE_IN:   # the house hangs its own pendant at (0, 120), its shade 262 to 288 above the floor
    box("Bedroom_CeilingLight", BED, (0, 120, 296), (56, 56, 6), glow_soft, mesh=CYLINDER, shadow=False)
soft = spot("Bedroom_Soft", BED, (0, 120, 255 if HOUSE_IN else 286), (0, 90, 0), 300.0, (0.9, 0.82, 0.74), 64.0, 900.0)
soft.get_component_by_class(unreal.LocalLightComponent).set_editor_property("volumetric_scattering_intensity", 0.3)
if not HOUSE_IN:
    skirting("Bedroom", BED, 2 * BHX, 2 * BHY, wood_dark)
if not bedroom_door:
    door_detail("Bedroom_Door", BED, (-BHX + 3, -150, 108), wood_dark, brass)
if not HOUSE_IN and not (prop("Bedroom_Curtains", BED, (-40, -BHY + 6, 262), -90, "BedroomCurtains", solid=False)   # cloth-simulated, on a rod
        or prop("Bedroom_Curtains", BED, (-40, -BHY + 9), 0, "Curtains", solid=False)):
    curtains("Bedroom_Window", BED, (-40, -BHY + 1, 172), 150, 150, curtain, wood_dark)
if not (prop("Bedroom_Dresser", BED, (140, BHY - 25), 0, "DresserT") or prop("Bedroom_Dresser", BED, (140, BHY - 26), 0, "Dresser")):
    box("Bedroom_Dresser", BED, (140, BHY - 24, 44), (150, 46, 88), wood_dark)
    box("Bedroom_DresserTop", BED, (140, BHY - 25, 90), (156, 52, 4), wood)
runner = prop("Bedroom_DresserRunner", BED, (140, BHY - 25, 92), 0, "DresserRunner", solid=False)   # over the grey panel in its top
box("Bedroom_DresserBox", BED, (100, BHY - 24, 98 + (1 if runner else 0)), (24, 16, 12), brass)
if not prop("Bedroom_DresserJar", BED, (190, BHY - 24, 93), 30, "KitchenCrock", solid=False, scale=(0.8, 0.8, 1.25)):   # the jug
    box("Bedroom_DresserJar", BED, (190, BHY - 24, 102), (10, 10, 20), linen, mesh=CYLINDER)
# his play, Nov 15 evening: "I still don't understand how I'm able to wash my face inside my bedroom": the dresser is a
# washstand, a basin on it beside the jug (the water pours into it)
box("Bedroom_Basin", BED, (140, BHY - 30, 97), (50, 50, 10), paint("Porcelain", (0.86, 0.85, 0.81), 0.2), mesh=CYLINDER)
box("Bedroom_BasinWater", BED, (140, BHY - 30, 102.2), (40, 40, 0.6), paint("BasinWater", (0.04, 0.06, 0.08), 0.03), mesh=CYLINDER, shadow=False)
picture("Bedroom_Mirror", BED, (140, BHY, 168), 92, 112, "y", wood, mirror)
picture("Bedroom_Picture_A", BED, (-170, BHY, 165), 62, 82, "y", wood_dark, linen, rug)
picture("Bedroom_Picture_B", BED, (-262, BHY, 150), 40, 40, "y", wood_dark, linen, dark)
picture("Bedroom_Picture_C", BED, (BHX, -BHY + 150, 192), 44, 34, "x", wood_dark, linen, dark)
picture("Bedroom_Picture_D", BED, (BHX, -BHY + 66, 192), 44, 34, "x", wood_dark, linen, brass)
picture("Bedroom_Picture_E", BED, (BHX, 170, 165), 72, 102, "x", wood_dark, linen, brass)
picture("Bedroom_Picture_F", BED, (-BHX, 150, 165), 82, 58, "x", wood_dark, linen, rug)
if not (prop("Bedroom_Chair", BED, (BHX - 58, BHY - 114), 200, "KitchenChairT") or prop("Bedroom_Chair", BED, (BHX - 58, BHY - 114), 200, "Chair")):   # the kitchen's spindle chair
    chair("Bedroom_Chair", BED, (BHX - 58, BHY - 114), 200, wood_dark)

# The other half of the room: somewhere to sit, a second pool of warm light, and three things tall enough to stand
# behind while someone fires from the door. Each is a generated piece once it exists; until then a plain box of
# the same footprint stands in, so the fight can be laid out and tested (stand-ins, and named so).
# The screen stood at (-330, -40), on the line between the door and the bed: the first frame of the first duel had
# it across the left third of the picture. It stands south of that line now, where a step puts it between him
# and whoever fires from the door.
if not (prop("Bedroom_Screen", BED, (-300, -235), 85, "ScreenT") or prop("Bedroom_Screen", BED, (-300, -235), 85, "Screen")):
    box("Bedroom_Screen_StandIn", BED, (-300, -235, 92), (180, 12, 184), wood_dark, rot=(0, 85, 0))
if prop("Bedroom_Bookcase_A", BED, (-BHX + 19, 130), -90, "BookcaseT"):   # two narrow ones where the wide one stood
    prop("Bedroom_Bookcase_B", BED, (-BHX + 19, 210), -90, "BookcaseT")
elif not prop("Bedroom_Bookcase", BED, (-BHX + 22, 170), -90, "Bookcase"):   # its front is +Y: turned to face the room
    box("Bedroom_Bookcase_StandIn", BED, (-BHX + 22, 170, 105), (38, 160, 210), wood_dark)
if not (prop("Bedroom_Armchair_A", BED, (-250, 270), -50, "ArmchairT") or prop("Bedroom_Armchair_A", BED, (-250, 270), -50, "Armchair")):
    box("Bedroom_Armchair_A_StandIn", BED, (-250, 270, 46), (86, 86, 92), curtain, rot=(0, -50, 0))
if not (prop("Bedroom_Armchair_B", BED, (-90, 330), -105, "ArmchairT") or prop("Bedroom_Armchair_B", BED, (-90, 330), -105, "Armchair")):
    box("Bedroom_Armchair_B_StandIn", BED, (-90, 330, 46), (86, 86, 92), curtain, rot=(0, -105, 0))
if not prop("Bedroom_LowTable", BED, (-170, 210), 0, "LowTable"):
    box("Bedroom_LowTable_StandIn", BED, (-170, 210, 22), (70, 70, 44), wood, mesh=CYLINDER)
if not prop("Bedroom_Trunk", BED, (BHX - 320, -BHY + 110), 90, "Trunk"):
    box("Bedroom_Trunk_StandIn", BED, (BHX - 320, -BHY + 110, 25), (50, 110, 50), wood_dark)
if not prop("Bedroom_StandingLamp", BED, (-340, 380), 0, "StandingLamp", solid=False):
    box("Bedroom_StandingLamp_Pole", BED, (-340, 380, 80), (4, 4, 160), brass, mesh=CYLINDER)
    box("Bedroom_StandingLamp_Shade", BED, (-340, 380, 168), (34, 34, 30), glow_warm, mesh=CYLINDER, shadow=False)
lamp("Bedroom_CornerLamp", BED, (-320, 360, 150), 650.0, (1.0, 0.74, 0.44), 950.0)
lamp("Bedroom_Fill", BED, (0, 0, 300), 280.0, (0.96, 0.84, 0.72), 1000.0, shadows=False)

lamp("Bedroom_DoorSpill", BED, (-BHX + 90, -150, 210), 170.0, (0.62, 0.72, 1.0), 520.0, shadows=False)
for i, kx in enumerate((-570, -380, -190, 0, 190, 380, 570)):
    kicker("Bedroom_Kicker_%d" % i, BED, (kx, 20, 325 if HOUSE_IN else 288), 110.0, (0.74, 0.84, 1.0))
# He used to start 1.8 m from the door wall: the camera behind him had nowhere to be and came to rest on top of the
# bookcase. Four metres of floor behind him now.
mark("Mark_BedroomEnter", BED, (-250, 60), 0)
mark("Mark_WifeStart", BED, (240, 20), 180)
mark("Mark_BedWash", BED, (140, 350), 90)   # at the dresser, facing it: he washes, she comes in behind him (his note 23)
mark("Mark_Frag1_Accused", BED, (-30, 40), 0)
mark("Mark_Frag1_Wife", BED, (105, 40), 180)
# inside the room (his note 28, Nov 13 night): from 8 m outside, through the lifted north wall, the back of the house's
# picture over the dresser hung in the frame as a black panel
shot("Shot_Frag1", BED, (40, 405, 150), (40, 40, 118), 60.0)
mark("Mark_Duel_Accused", BED, (-60, 30), 0)
mark("Mark_Duel_Wife", BED, (240, 20), 180)
mark("Mark_BedroomDoor", BED, (-BHX + 60, -150), 20)
shot("Shot_BedroomDoor", BED, (-140, 120, 150), (-BHX + 60, -150, 140), 30.0)
fighter("Wife", "/Script/AsCharged.ACEnemy", BED, (240, 20), 180, unreal.ACBody.WIFE, "Wife")
brother = fighter("Brother", "/Script/AsCharged.ACEnemy", BED, (-BHX + 60, -150), 20, unreal.ACBody.BROTHER, "Brother")
brother.set_editor_property("bRanged", True)

# ------------------------------------------------------------------------------------------------ the roof: moonlight from behind, a city far below
ROOF = (9000.0, 9000.0, 0.0)
box("Roof_Slab", ROOF, (0, 0, -20), (1400, 1000, 40), roof_tar)
# brick parapets under a stone coping (script-made, bricks at true size); lifted out when one stands between a
# camera and the fighters, like the walls
for label, at, yaw, name, size in (("Roof_Parapet_NX", (-690, 0), 90, "ParapetShort", (20, 1000, 44)),
                                   ("Roof_Parapet_PY", (0, 490), 0, "ParapetLong", (1400, 20, 44)),
                                   ("Roof_Parapet_NY", (0, -490), 0, "ParapetLong", (1400, 20, 44))):
    wall = prop(label, ROOF, at, yaw, name)
    if wall:
        cut_away(wall)
    else:
        box(label, ROOF, (at[0], at[1], 22), size, stone, True)
# Tripo pieces (Codex, Nov 13) where they exist: a brick chimney stack with its pot, a riveted tank on legs, the stair hut
if not prop("Roof_Chimney", ROOF, (-300, -300), 20, "ChimneyStack"):
    box("Roof_Chimney", ROOF, (-300, -300, 110), (110, 110, 220), dark)
    box("Roof_ChimneyCap", ROOF, (-300, -300, 226), (130, 130, 12), stone)
box("Roof_Hatch", ROOF, (-540, -120, 60), (160, 130, 120), dark)   # everything tall stands on the far side: the near side is kept clear for the camera
if not prop("Roof_Tank", ROOF, (60, -360), 15, "WaterTank"):
    box("Roof_Tank", ROOF, (60, -360, 190), (150, 150, 150), dark, mesh=CYLINDER)
    for dx in (-1, 1):
        for dy in (-1, 1):
            box("Roof_TankLeg_%d%d" % (dx, dy), ROOF, (60 + dx * 50, -360 + dy * 50, 58), (8, 8, 116), black)
if not prop("Roof_Mast", ROOF, (-560, -420), 0, "RoofMast", solid=False):   # a lattice mast (script-made)
    box("Roof_Mast", ROOF, (-560, -420, 190), (5, 5, 380), black)
    box("Roof_MastBar_A", ROOF, (-560, -420, 330), (5, 120, 4), black)
    box("Roof_MastBar_B", ROOF, (-560, -420, 280), (5, 80, 4), black)
# The moon and the stars are drawn by the sky (see sky(), at the end of the outdoor sets).
for i in range(22):
    # a ring of dark towers below and around, each with a few lit windows on the side that faces the roof
    angle = random.uniform(0, 6.283)
    distance = random.uniform(2600, 5600)
    bx, by = distance * math.cos(angle), distance * math.sin(angle)
    width, top = random.uniform(380, 820), random.uniform(-900, 760)
    box("Roof_Tower_%d" % i, ROOF, (bx, by, top - 2500), (width, width, 5000), black, rot=(0, math.degrees(angle), 0), shadow=False)
    for k in range(random.randint(3, 9)):
        nearer = (distance - width / 2 - 6) / distance
        side = random.uniform(-0.42, 0.42) * width
        wx = bx * nearer - side * math.sin(angle)
        wy = by * nearer + side * math.cos(angle)
        box("Roof_Tower_%d_Win_%d" % (i, k), ROOF, (wx, wy, top - random.uniform(60, 900)), (4, 16, 22), glow_city, rot=(0, math.degrees(angle), 0), shadow=False)
# The roof is an arena and was a bare slab. Everything tall still stands on the far side (the camera's side
# stays clear), and the floor gets seams and standing water for the moon and the city to lie in.
for i, x in enumerate(range(-600, 700, 200)):
    box("Roof_Seam_%d" % i, ROOF, (x, 0, 0.3), (3, 960, 0.6), black, shadow=False)
for i, (px, py, sx, sy) in enumerate([(-170, 150, 250, 150), (240, -110, 190, 120), (500, 190, 280, 170), (-480, 250, 180, 130), (40, 330, 160, 100)]):
    box("Roof_Puddle_%d" % i, ROOF, (px, py, 0.5), (sx, sy, 0.6), wet, mesh=CYLINDER, shadow=False)
# the stair hut they came up by: a door left open, a warm bulb over it, the one warm thing up here
# (the Tripo hut came with a 1.2 m door: it stands 4.2 m so its door is a man's height, 3 m by 2 m on the roof)
hut = prop("Roof_Hut", ROOF, (390, -390), 0, "AccessHut")
if not hut:
    box("Roof_Hut", ROOF, (390, -400, 118), (260, 150, 236), stone)
_hut = [a for a in actors.get_all_level_actors() if a.get_actor_label() == "Roof_Hut"]
if _hut:
    _hut[0].set_editor_property("tags", [unreal.Name("RoofHut")])
# His note (Nov 13 night): the hut reads as a cottage. claude-side's stairhead (Handoff/house/INSTALL.md, last section):
# squat, flat-roofed, the house's brick and an iron door, placed beside it hidden; ac.Stairhead 1 swaps them at play.
if eal.does_asset_exist("/Game/Props/House/SM_House_RoofStairhead/StaticMeshes/SM_House_RoofStairhead"):
    for _label, _mesh, _at, _yaw in (("Roof_Stairhead", "RoofStairhead", (390, -400, 0), 0.0),
                                     ("Roof_StairheadDoor", "RoofStairheadDoor", (390 - 44, -290 + 12, 0), -70.0)):
        _a = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(ROOF, *_at), unreal.Rotator(0, 0, 0))
        _a.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=_yaw), False)
        _a.set_actor_label(_label)
        _a.static_mesh_component.set_static_mesh(house_mesh(_mesh))
        _a.set_editor_property("tags", [unreal.Name("Stairhead")])
        _a.set_actor_hidden_in_game(True)
# Cover for the pistol duel (Nov 12, evening): a bullet stops at whatever stands between the two men, so the open
# middle of the roof gets three things to stand behind. Tall pieces are hidden by themselves in the story's wide shot.
# None of them stands on the line between the two marks: the duel opens with each man in the other's sights.
if not prop("Roof_Stack_A", ROOF, (-230, 190), -35, "ChimneyStack", scale=(1.15, 1.0, 0.86)):
    box("Roof_Stack_A", ROOF, (-230, 190, 95), (120, 90, 190), stone)
    box("Roof_Stack_A_Cap", ROOF, (-230, 190, 196), (136, 106, 12), dark)
if not prop("Roof_Stack_B", ROOF, (190, -170), 70, "ChimneyStack", scale=(1.1, 1.2, 0.8)):
    box("Roof_Stack_B", ROOF, (190, -170, 95), (110, 110, 190), stone)
    box("Roof_Stack_B_Cap", ROOF, (190, -170, 196), (126, 126, 12), dark)
if not prop("Roof_AirUnit", ROOF, (30, 230), 0, "RoofAirUnit"):   # louvred, fans on top (script-made)
    box("Roof_AirUnit", ROOF, (30, 230, 75), (210, 84, 150), dark)
    box("Roof_AirUnit_Top", ROOF, (30, 230, 153), (220, 94, 6), stone)
if hut:
    # the hut's own metal door, shut behind them, under its bulb (a doorway drawn over it read as a flat panel)
    box("Roof_HutBulb", ROOF, (390, -284, 234), (10, 10, 10), glow_warm, mesh=SPHERE, shadow=False)
    lamp("Roof_HutLight", ROOF, (390, -250, 190), 260.0, (1.0, 0.72, 0.42), 700.0)
else:
    box("Roof_HutRoof", ROOF, (390, -396, 240), (286, 176, 10), dark)
    box("Roof_HutDoorway", ROOF, (390, -323, 104), (92, 5, 204), glow_soft, shadow=False)
    box("Roof_HutDoor", ROOF, (452, -290, 104), (6, 70, 204), wood_dark, rot=(0, 24, 0))
    box("Roof_HutBulb", ROOF, (390, -318, 222), (10, 10, 10), glow_warm, mesh=SPHERE, shadow=False)
    lamp("Roof_HutLight", ROOF, (390, -280, 200), 260.0, (1.0, 0.72, 0.42), 700.0)
# vents and a pipe run along the far wall; a red beacon on the mast
for i, (vx, vy) in enumerate(((600, -420), (620, -330))):   # clear of the hut's 3 m width
    if not prop("Roof_Vent_%d" % i, ROOF, (vx, vy), 0, "RoofVent"):
        box("Roof_Vent_%d" % i, ROOF, (vx, vy, 36), (56, 56, 72), dark)
        box("Roof_VentCap_%d" % i, ROOF, (vx, vy, 78), (72, 72, 8), stone)
box("Roof_Pipe", ROOF, (-60, -468, 30), (10, 10, 1150), dark, rot=(90, 0, 0), mesh=CYLINDER)
box("Roof_Pipe_Up", ROOF, (-630, -468, 62), (10, 10, 70), dark, mesh=CYLINDER)
box("Roof_Beacon", ROOF, (-560, -420, 384), (9, 9, 9), glow_red, mesh=SPHERE, shadow=False)
lamp("Roof_BeaconLight", ROOF, (-560, -420, 384), 40.0, (1.0, 0.12, 0.08), 500.0, shadows=False)
# a nearer ring of lower roofs, so the city is around the roof and not only far away
for i in range(18):
    angle = random.uniform(0, 6.283)
    distance = random.uniform(1500, 2500)
    bx, by = distance * math.cos(angle), distance * math.sin(angle)
    width, top = random.uniform(300, 620), random.uniform(-650, 150)
    box("Roof_Near_%d" % i, ROOF, (bx, by, top - 1200), (width, width, 2400), black, rot=(0, math.degrees(angle), 0), shadow=False)
    for k in range(random.randint(6, 16)):
        nearer = (distance - width / 2 - 6) / distance
        side = random.uniform(-0.44, 0.44) * width
        wx = bx * nearer - side * math.sin(angle)
        wy = by * nearer + side * math.cos(angle)
        box("Roof_Near_%d_Win_%d" % (i, k), ROOF, (wx, wy, top - random.uniform(40, 700)), (4, 20, 28),
            glow_city if random.random() < 0.7 else glow_cold, rot=(0, math.degrees(angle), 0), shadow=False)
lamp("Roof_Moonlight", ROOF, (560, -900, 780), 30000.0, (0.58, 0.70, 1.0), 3400.0)
lamp("Roof_Bounce", ROOF, (420, 900, 320), 2600.0, (0.42, 0.54, 0.95), 2400.0, shadows=False)
lamp("Roof_CityGlow", ROOF, (1500, -200, -300), 9000.0, (1.0, 0.62, 0.34), 2600.0, shadows=False)
for i, kx in enumerate(range(-600, 700, 240)):
    kicker("Roof_Kicker_%d" % i, ROOF, (kx, 0, 330), 190.0, (0.66, 0.78, 1.0), 560.0)
mark("Mark_Frag2_Accused", ROOF, (330, 0), 0)
mark("Mark_Frag2_Brother", ROOF, (650, 0), 180)
mark("Mark_Roof_Accused", ROOF, (-420, 0), 0)
mark("Mark_Roof_Brother", ROOF, (420, 0), 180)
shot("Shot_RoofWide", ROOF, (-100, 900, 240), (200, 0, 100), 40.0)
shot("Shot_Frag2", ROOF, (490, 1300, 136), (490, 0, 122), 34.0)

# ------------------------------------------------------------------------------------------------ the front of the house: night, then fire
FRONT = (-9000.0, 9000.0, 0.0)
box("Front_Ground", FRONT, (0, 0, -20), (3400, 2800, 40), ground)
box("Front_Path", FRONT, (-260, 0, 1), (1100, 130, 2), path_wet)
# The house (Tripo, Codex, Nov 13): a two-storey brick terrace house sized from its render so its door is 104 x 216.
# Its wall stands at x 350 where the drawn facade stood; the door is 17 cm in (x 367), the step reaches x 252;
# windows at y -207 and 207 below (sills at z 115), and y -207, 0, 207 above (sills at z 374). The neighbours are the
# same terrace to the left and the bay-window house to the right. The car Codex made is left out (a look-alike).
house = prop("Front_House", FRONT, (554, 0), 0, "HouseTerraced")
if house:
    prop("Front_House_Left", FRONT, (554, -725), 0, "HouseTerraced")
    prop("Front_House_Right", FRONT, (730, 792), 0, "HouseBay")
    box("Front_Door", FRONT, (365, 0, 158), (2, 104, 216), black)   # the doorway: the dark inside, over the model's shut door
    # "He left the door open": the leaf stands out, hinged on the right jamb, 70 degrees from shut.
    box("Front_DoorLeaf", FRONT, (318, 34, 152), (5, 104, 204), wood, rot=(0, -70, 0))
    box("Front_DoorKnob", FRONT, (279, 20, 146), (7, 7, 7), brass, rot=(0, -70, 0))
    # the yard: privet along both sides, a bush under each front window, two bare trees, a lamp by the path, a bin and
    # a bicycle against the house; the brick gate stands behind the fragment's camera (where the old one stood it
    # would fill the lens)
    for side, tag in ((-1, "L"), (1, "R")):
        for k, hx in enumerate((-670, -450, -230, -10)):
            prop("Front_Hedge_%s_%d" % (tag, k), FRONT, (hx, side * 420), 0, "PrivetHedge")
        prop("Front_Bush_%s" % tag, FRONT, (300, side * 207), 0, "PrivetBush", solid=False)
    prop("Front_Tree", FRONT, (-420, 640), 30, "WinterTree", solid=False)
    prop("Front_Tree2", FRONT, (-560, -620), -70, "WinterTree", solid=False, scale=(0.9, 0.9, 0.88))
    prop("Front_Gate", FRONT, (-950, 0), 0, "GardenGate")
    prop("Front_LampPost", FRONT, (-420, -110), 0, "StreetLampT")
    lamp("Front_LampLight", FRONT, (-420, -110, 355), 240.0, (0.66, 0.78, 1.0), 800.0)
    prop("Front_Dustbin", FRONT, (296, -330), 25, "Dustbin")
    prop("Front_Bicycle", FRONT, (305, 300), 92, "BicycleT", solid=False)
else:
    box("Front_Facade", FRONT, (380, 0, 300), (60, 1300, 600), house_wall)
    box("Front_Gable", FRONT, (380, 0, 640), (70, 1380, 80), wood_dark)
    box("Front_Eave", FRONT, (330, 0, 600), (160, 1380, 14), wood_dark)
    box("Front_Door", FRONT, (347, 0, 108), (8, 104, 216), black)   # the doorway: the dark inside
    # "He left the door open": the leaf stands out into the porch, hinged on the right jamb, 70 degrees from shut.
    # It clears the step (top at 16) it swings over.
    box("Front_DoorLeaf", FRONT, (296, 34, 120), (5, 104, 204), wood, rot=(0, -70, 0))
    box("Front_DoorKnob", FRONT, (257, 20, 112), (7, 7, 7), brass, rot=(0, -70, 0))
    box("Front_DoorFrame_L", FRONT, (345, -56, 112), (12, 9, 224), wood_dark)
    box("Front_DoorFrame_R", FRONT, (345, 56, 112), (12, 9, 224), wood_dark)
    box("Front_DoorFrame_T", FRONT, (345, 0, 222), (12, 122, 9), wood_dark)
    box("Front_Step", FRONT, (300, 0, 8), (90, 180, 16), stone)
    box("Front_Porch", FRONT, (290, 0, 250), (130, 240, 10), wood_dark)
    box("Front_Post_L", FRONT, (236, -110, 125), (9, 9, 250), wood_dark)
    box("Front_Post_R", FRONT, (236, 110, 125), (9, 9, 250), wood_dark)
    for i, (wy, wz) in enumerate([(-360, 170), (360, 170), (-360, 440), (0, 440), (360, 440)]):
        window("Front_Window_%d" % i, FRONT, (348, wy, wz), 110, 130, "x", black, wood_dark)
    for i in range(9):
        box("Front_Fence_L_%d" % i, FRONT, (-780 + i * 110, -420, 45), (7, 7, 90), wood_dark)
        box("Front_Fence_R_%d" % i, FRONT, (-780 + i * 110, 420, 45), (7, 7, 90), wood_dark)
    box("Front_FenceRail_L", FRONT, (-340, -420, 70), (900, 4, 6), wood_dark)
    box("Front_FenceRail_R", FRONT, (-340, 420, 70), (900, 4, 6), wood_dark)
    box("Front_Tree_Trunk", FRONT, (-420, 640, 190), (26, 26, 380), black, rot=(4, 0, -6))
    box("Front_Tree_Branch_A", FRONT, (-400, 600, 420), (14, 14, 240), black, rot=(0, 0, 38))
    box("Front_Tree_Branch_B", FRONT, (-450, 700, 400), (12, 12, 200), black, rot=(20, 0, -40))
    # the yard: a gate, bushes under the windows, a second tree, a lamp post by the path
    box("Front_GatePost_L", FRONT, (-800, -70, 60), (12, 12, 120), wood_dark)
    box("Front_GatePost_R", FRONT, (-800, 70, 60), (12, 12, 120), wood_dark)
    box("Front_Gate", FRONT, (-830, 96, 50), (5, 90, 84), wood_dark, rot=(0, 62, 0))
    for i, (by, bw) in enumerate([(-360, 190), (-170, 120), (190, 130), (370, 200)]):
        box("Front_Bush_%d" % i, FRONT, (300, by, 34), (70, bw, 68), ground)
        box("Front_BushTop_%d" % i, FRONT, (296, by + 14, 74), (54, bw * 0.6, 26), ground)
    box("Front_Tree2_Trunk", FRONT, (-560, -620, 170), (22, 22, 340), black, rot=(-5, 0, 5))
    box("Front_Tree2_Branch_A", FRONT, (-585, -590, 380), (12, 12, 210), black, rot=(0, 0, -36))
    box("Front_Tree2_Branch_B", FRONT, (-540, -660, 360), (10, 10, 180), black, rot=(-24, 0, 34))
    box("Front_LampPost", FRONT, (-420, -110, 150), (7, 7, 300), black)
    box("Front_LampArm", FRONT, (-420, -85, 296), (5, 50, 5), black)
    box("Front_LampHead", FRONT, (-420, -62, 288), (16, 16, 12), glow_cold, mesh=SPHERE, shadow=False)
    lamp("Front_LampLight", FRONT, (-420, -62, 276), 240.0, (0.66, 0.78, 1.0), 800.0)
    box("Front_Chimney", FRONT, (400, -420, 720), (70, 90, 160), house_wall)
lamp("Front_Night", FRONT, (-700, -500, 700), 2200.0, (0.50, 0.62, 1.0), 2800.0).set_editor_property("tags", [unreal.Name("Front_Night")])
lamp("Front_Porchlight", FRONT, (250, 0, 236), 130.0, (1.0, 0.78, 0.5), 520.0)
# The flames start half a metre under each fire's place: at the doorstep, and at the sills of two windows.
if house:   # in the new house's doorway (step top at 50) and at the sills of its lower-left and upper-right windows,
    # close to the wall: 40 cm out (where the drawn facade had them) they hung in the air seen from the side; 10 cm out
    # the brick reveals cut the window flames off square
    fire("Front_Fire_Door", FRONT, (357, 0, 100), 1900.0, 180)
    fire("Front_Fire_Left", FRONT, (325, -207, 170), 1100.0, 180)
    fire("Front_Fire_Up", FRONT, (325, 207, 430), 1400.0, 180)
else:
    fire("Front_Fire_Door", FRONT, (300, 0, 75), 1900.0, 180)
    fire("Front_Fire_Left", FRONT, (310, -360, 160), 1100.0, 180)
    fire("Front_Fire_Up", FRONT, (310, 360, 430), 1400.0, 180)
# Tagged so the fire can take them over (his note 12, Nov 13 night: lit blue from the front with the flames behind him;
# ACDirector::SetFire warms the kicker, moves it to the fire's side and takes the cold night down).
_fk = kicker("Front_Kicker", FRONT, (-90, 0, 330), 140.0, (0.70, 0.80, 1.0), 520.0)
_fk.set_editor_property("tags", [unreal.Name("Front_Kicker")])
_fk.root_component.set_mobility(unreal.ComponentMobility.MOVABLE)
mark("Mark_Frag3_Accused", FRONT, (-60, 0), 180)
shot("Shot_Frag3", FRONT, (-820, 110, 118), (-60, 0, 125), 36.0)

# ------------------------------------------------------------------------------------------------ the hall of the last charge: the court and the house, wrong
DREAM = (0.0, 18000.0, 0.0)


def build_dream_hall():
    """The hall of the last charge, the 114 (lane/charge owns this function, Nov 14). His note after playing it: big
    enough that all 114 stand in it at once. 60 m by 36 m: colonnades along the walls, the floor open between, three
    rows of lamps; the bench at the far end."""
    room("Dream", DREAM, 5600, 3600, 900, dream_red, black, black)
    for i in range(9):
        for side in (1, -1):
            box("Dream_Pillar_%d_%s" % (i, "L" if side > 0 else "R"), DREAM, (-2300 + i * 560, side * 1500, 450), (60, 60, 900), black)
    box("Dream_Bench", DREAM, (2500, 0, 112), (60, 420, 224), wood_dark)
    box("Dream_Platform", DREAM, (2650, 0, 75), (260, 520, 150), wood_dark)
    # the court and the house, wrong: their furniture hangs in the air over the floor (high, over the charge's
    # camera and its follow spot, and casting nothing: at 3-6 m they stood in his lens and put him in their shadow)
    box("Dream_Bed", DREAM, (-900, 1100, 740), (214, 164, 44), wood_dark, rot=(14, 30, 22), shadow=False)
    box("Dream_Table", DREAM, (300, -1000, 700), (190, 95, 8), wood, rot=(-20, 50, 12), shadow=False)
    box("Dream_Door", DREAM, (1300, 800, 720), (104, 8, 216), wood_dark, rot=(0, 24, 16), shadow=False)
    box("Dream_Dock", DREAM, (-300, -600, 790), (150, 170, 104), wood_dark, rot=(30, 10, -18), shadow=False)
    for i in range(7):
        for row, y in enumerate((-1000, 0, 1000)):
            if y != 0 and i % 2:
                continue   # the side rows every other lamp (fifteen in all: a light each frame is not free)
            lamp("Dream_Lamp_%d_%d" % (i, row), DREAM, (-2400 + i * 800, y, 700), 2400.0, (1.0, 0.24, 0.17), 1500.0 if y == 0 else 1700.0, shadows=(y == 0))
    for i in range(6):
        for y in (-1000, 0, 1000):
            kicker("Dream_Kicker_%d_%d" % (i, y), DREAM, (-2100 + i * 840, y, 460), 520.0, (1.0, 0.66, 0.6), 900.0)
    mark("Mark_DreamStart", DREAM, (-2500, 0), 0)
    mark("Mark_DreamEnd", DREAM, (2330, 0), 0)
    # the opening picture: high over his shoulder, the whole firm on the floor below, the bench far off
    shot("Shot_DreamWide", DREAM, (-2950, 0, 520), (-400, 0, 40), 68.0)
    # His family's play (Nov 14 night): the end "isn't posed correctly or angled correctly, it's a bit confusing" (behind
    # his shoulder at 36 degrees his head left the picture). Now low and to his side, wide: all of him lunging at the
    # bench and the judge above it bringing the gavel down, in one frame.
    # His play: from the side "the entire judge illusion falls apart" (a man standing on a box, nothing behind him). Now
    # from low behind Clyde's left shoulder: Clyde from the hips up, his blade raised, the judge seated over the bench
    # beyond him with the red wall and the bench's light behind; the bench hides the judge's legs.
    shot("Shot_DreamJudge", DREAM, (1900, -300, 140), (2480, 0, 200), 50.0)
    dream_judge = fighter("DreamJudge", "/Script/AsCharged.ACExtra", DREAM, (2560, 0), 180, unreal.ACBody.JUDGE, "DreamJudge")
    dream_judge.set_actor_location(V(DREAM, 2560, 0, 150 + 92), False, True)
    dream_judge.set_editor_property("StartPose", "Preside")
    dream_judge.set_editor_property("RightHeld", unreal.ACHeld.GAVEL)
    for row in range(8):
        for col in range(3):
            figure = fighter("Crowd_%d_%d" % (row, col), "/Script/AsCharged.ACExtra", DREAM,
                             (-2000 + row * 420 + (col % 2) * 110, (col - 1) * 330), 180, unreal.ACBody.FACELESS, "Crowd")
            figure.set_editor_property("StartPose", "Watch")
    # The last shot reads (his note 45, Nov 14): a cold key from high in front on the bench, a rim on Clyde at the end
    # mark, and the camera low behind his shoulder looking up at the gavel (it was a red-black smear).
    spot("Dream_BenchKey", DREAM, (1900, -260, 760), (2560, 0, 260), 9000.0, (0.86, 0.90, 1.0), 26.0)
    kicker("Dream_EndRim", DREAM, (2430, 0, 300), 900.0, (1.0, 0.86, 0.80), 380.0)
    kicker("Dream_JudgeRim", DREAM, (2700, 0, 420), 900.0, (1.0, 0.70, 0.60), 380.0)


build_dream_hall()

# ------------------------------------------------------------------------------------------------ the exhibit room: what the settings are shown on
# The settings cut to a scene that shows the chosen line. Those scenes were the film's own (bedroom, roof, the
# house alight) until the human said, Nov 13: "dont use actual in game scenes as examples... dont want spoilers if
# u r pre tuing settings before playing". This room is in no scene of the film: two figures with no faces, and one
# corner for each kind of thing a setting changes.
SHOW = (9000.0, 18000.0, 0.0)
room("Show", SHOW, 1400, 1000, 360, bedroom_wall, court_floor, black)
lamp("Show_Lamp", SHOW, (0, -40, 320), 900.0, (1.0, 0.84, 0.64), 1300.0)
for i, kx in enumerate((-200, 0, 200)):
    kicker("Show_Kicker_%d" % i, SHOW, (kx, 0, 345), 110.0, (0.74, 0.84, 1.0))
# the middle: two figures and things with surfaces behind them (cloth, painted wood)
mark("Mark_Show_A", SHOW, (-68, 0), 0)
mark("Mark_Show_B", SHOW, (68, 0), 180)
mark("Mark_Show_Centre", SHOW, (0, 0), 0)
fighter("Show_A", "/Script/AsCharged.ACExtra", SHOW, (-68, 0), 0, unreal.ACBody.FACELESS, "ShowA")
fighter("Show_B", "/Script/AsCharged.ACExtra", SHOW, (68, 0), 180, unreal.ACBody.FACELESS, "ShowB")
box("Show_Rug", SHOW, (0, 0, 1), (420, 300, 2), rug)
prop("Show_Bookcase", SHOW, (0, 478), 0, "Bookcase")
prop("Show_Armchair", SHOW, (-210, 400), -20, "Armchair")
prop("Show_Trunk", SHOW, (200, 410), 8, "Trunk")
picture("Show_Picture", SHOW, (330, 500, 175), 72, 96, "y", wood_dark, linen, rug)
shot("Shot_Show_Close", SHOW, (-60, -360, 150), (150, 0, 112), 58.0)
# one corner: standing water, brass and a mirror (reflections, ray tracing)
box("Show_Water", SHOW, (-430, 250, 1.2), (330, 250, 1.4), wet)
box("Show_Ball", SHOW, (-455, 285, 46), (90, 90, 90), brass, mesh=SPHERE)
picture("Show_Mirror", SHOW, (-700, 250, 165), 230, 190, "x", wood_dark, mirror)
box("Show_RedStrip", SHOW, (-694, 250, 300), (4, 230, 10), glow_red, shadow=False)
lamp("Show_MirrorLamp", SHOW, (-420, 120, 250), 320.0, (1.0, 0.76, 0.46), 700.0)
shot("Shot_Show_Mirror", SHOW, (-40, -170, 185), (-330, 340, 70), 66.0)
# one corner: a window and its shaft (light in the air, grain, the corners of the frame)
window("Show_Window", SHOW, (699, -250, 230), 160, 200, "x", glow_cold, wood_dark)
shaft = spot("Show_Shaft", SHOW, (672, -250, 300), (300, -250, 0), 2600.0, (0.74, 0.86, 1.0), 20.0, 900.0)
shaft.get_component_by_class(unreal.LocalLightComponent).set_editor_property("volumetric_scattering_intensity", 6.0)
shot("Shot_Show_Shaft", SHOW, (-120, -470, 160), (478, -360, 150), 62.0)
# one corner: a small fire in a brazier (effects, the lens, the brightest thing)
box("Show_Brazier", SHOW, (450, 320, 30), (64, 64, 60), black)
fire("Show_Fire", SHOW, (450, 320, 66), 520.0, 215)
shot("Shot_Show_Fire", SHOW, (190, -60, 165), (520, 250, 120), 62.0)   # from beside the two figures, not through them

# ------------------------------------------------------------------------------------------------ the night sky over the two outdoor sets
def sky(name, origin, moon=None, radius=7200.0, lift=1.0):
    """The night sky over an outdoor set: a great sphere seen from inside, wearing the sky material. moon: where
    the moon hangs, as a point seen from the set's middle (only its direction counts). The sets stand 9000 apart,
    so a sky of this size closes round one set and no other; indoors, a lifted wall still shows the dark."""
    inst, path = _instance("MI_Sky_" + name, SKY)
    if moon:
        length = math.sqrt(sum(v * v for v in moon))
        mel.set_material_instance_vector_parameter_value(inst, "MoonDir", unreal.LinearColor(moon[0] / length, moon[1] / length, moon[2] / length, 0.0))
    mel.set_material_instance_scalar_parameter_value(inst, "Moon", 1.0 if moon else 0.0)
    mel.set_material_instance_scalar_parameter_value(inst, "Lift", lift)
    eal.save_asset(path)
    across = 2.0 * radius
    actor = box(name + "_Sky", origin, (0, 0, 0), (across, across, across), inst, mesh=SPHERE, shadow=False)
    comp = actor.static_mesh_component
    # Nothing touches the sky: no body, no camera arm, no bullet. (The ball it is made of is solid by default.)
    comp.set_editor_property("use_default_collision", False)
    comp.set_collision_profile_name("NoCollision")
    comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    # Its faint light is for the eye and for reflections in the wet roof, not for lighting the set.
    comp.set_editor_property("affect_dynamic_indirect_lighting", False)
    actor.set_editor_property("tags", [unreal.Name("Sky")])
    return actor


sky("Roof", ROOF, moon=(1150, -6200, 820))
sky("Front", FRONT)
if HOUSE_IN:   # round the house and the hotel across the yard, 17 m south of the bedroom
    sky("House", (HOUSE[0] + 400, HOUSE[1] - 400, 0.0), moon=(400, -6000, 2200), radius=4200.0, lift=22.0)   # seen through windows (notes 15, 25)

# ------------------------------------------------------------------------------------------------ the street: where the director's cut opens
STREET = (-30000.0, -30000.0, 0.0)   # far from every other set; its own sky closes round it
STREET_DIR = "/Game/Street"
_STREET_JSON = _os.path.join(unreal.Paths.project_dir(), "..", "Handoff", "street", "street_layout.json")
# lit windows (yellow in the texture: G minus B) and neon tubes (the brightest channel): (mode, threshold, strength)
STREET_GLOW = {"StTerraceA": (0, 0.18, 30.0), "StTerraceB": (0, 0.18, 30.0), "StTerraceC": (0, 0.18, 30.0),
               "StHomeEnd": (0, 0.18, 45.0), "StBarBuilding": (0, 0.30, 2.5), "StBus": (0, 0.18, 18.0),
               "StreetLamp": (0, 0.15, 120.0), "StLampB": (0, 0.15, 120.0),   # 60 read dull (his play, Nov 15 evening)
               "StNeonGlass": (1, 0.30, 160.0), "StNeonMoon": (1, 0.30, 160.0), "StNeonArrow": (1, 0.30, 160.0)}
# what stops feet: houses, walls, cars, the bus, the lamps and the small street furniture (a box round each)
STREET_SOLID = {"StTerraceA", "StTerraceB", "StTerraceC", "StHomeEnd", "StBarBuilding", "StShopShut", "StWall", "StBus",
                "StBusShelter", "Car", "StCarB", "StVan", "StreetLamp", "StLampB", "StPole", "StBollard", "StHydrant",
                "StPillarBox", "Dustbin", "Bench", "StBarTable", "StCrates", "StChalkboard"}
STREET_LANTERN = 385.0    # the lantern's height: SM_StreetLamp has no arm, its head sits on the post at 4 m
STREET_LAMP_CD = 1500.0   # a warm pool on the wet road, judged at the film's grey of 5 (900 was "weirdly dull", Nov 15 evening)
STREET_MOON_LUX = 1.5     # the moon: enough to read the roofs and the edges, not to light the street
STREET_DOOR_X = 10050.0   # his doorstep, the walk's end
STREET_END_X = 8430.0     # the road's end: his gate's pavement, then his terrace's front gardens (Nov 15)
STREET_MIST = (0.0, 0.35, 0.9)              # the mist: radial extinction, height extinction, height falloff
STREET_MIST_SCALE = (75.0, 32.0, 10.0)      # its sphere over the street (bus to the back rows)
STREET_HALO = 2.5                           # how much each lamp lights the mist round it
# the vehicles were fitted nose to +X already; the layout turned them across the road (as in the Blender preview)
STREET_YAW_FIX = {"StBus": 90.0, "StCarB": 90.0, "StVan": 90.0, "Car": 90.0, "Bicycle": 90.0}


def street_mesh(piece):
    path = "%s/SM_%s/StaticMeshes/SM_%s" % (STREET_DIR, piece, piece)
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def street_material(name, build):
    path = STREET_DIR + "/" + name
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, STREET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    build(mat)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return mat


def _street_ground(mat):
    """A generated tiling picture laid in world space every Tile cm, darkened by Tint (the Blender reference's)."""
    pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, 0)
    mask = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -700, 0)
    mask.set_editor_property("r", True)
    mask.set_editor_property("g", True)
    mask.set_editor_property("b", False)
    mel.connect_material_expressions(pos, "", mask, "")
    tile = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 140)
    tile.set_editor_property("parameter_name", "Tile")
    tile.set_editor_property("default_value", 300.0)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -500, 40)
    mel.connect_material_expressions(mask, "", uv, "A")
    mel.connect_material_expressions(tile, "", uv, "B")
    tex = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -320, 0)
    tex.set_editor_property("parameter_name", "Tex")
    mel.connect_material_expressions(uv, "", tex, "UVs")
    tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -320, 260)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.16, 0.16, 0.18, 1.0))
    times = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, 80)
    mel.connect_material_expressions(tex, "RGB", times, "A")
    mel.connect_material_expressions(tint, "", times, "B")
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -320, 420)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.7)
    # His play, Nov 15 evening: the wet road "looks like wet plastic" ("the rain puddles maybe?"): one gloss over a flat
    # road is one mirror. The picture's light grit now reads drier than its dark tar, and broad puddles (a slow noise in
    # world space) lie mirror-flat and a shade darker; "Puddles" scales them (the garden's soil has fewer).
    hi = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -100, 420)
    hi.set_editor_property("const_b", 0.45)
    mel.connect_material_expressions(rough, "", hi, "A")
    grit = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 80, 420)
    mel.connect_material_expressions(rough, "", grit, "A")
    mel.connect_material_expressions(hi, "", grit, "B")
    mel.connect_material_expressions(tex, "R", grit, "Alpha")
    noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -320, 620)
    noise.set_editor_property("scale", 0.0035)
    noise.set_editor_property("levels", 2)
    noise.set_editor_property("output_min", 0.0)
    noise.set_editor_property("output_max", 1.0)
    noise.set_editor_property("quality", 1)
    mel.connect_material_expressions(pos, "", noise, "Position")
    low = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -100, 620)
    low.set_editor_property("const_b", 0.7)   # fewer puddles (0.6: "a bit too many", his play, Nov 15 night)
    mel.connect_material_expressions(noise, "", low, "A")
    sharp = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 60, 620)
    sharp.set_editor_property("const_b", 9.0)
    mel.connect_material_expressions(low, "", sharp, "A")
    amount = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, 60, 720)
    amount.set_editor_property("parameter_name", "Puddles")
    amount.set_editor_property("default_value", 1.0)
    scaled = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 220, 640)
    mel.connect_material_expressions(sharp, "", scaled, "A")
    mel.connect_material_expressions(amount, "", scaled, "B")
    puddle = mel.create_material_expression(mat, unreal.MaterialExpressionSaturate, 380, 640)
    mel.connect_material_expressions(scaled, "", puddle, "")
    wet = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 540, 460)
    mel.connect_material_expressions(grit, "", wet, "A")
    wet.set_editor_property("const_b", 0.03)
    mel.connect_material_expressions(puddle, "", wet, "Alpha")
    dark = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 540, 200)
    dark.set_editor_property("const_a", 1.0)
    dark.set_editor_property("const_b", 0.6)
    mel.connect_material_expressions(puddle, "", dark, "Alpha")
    darker = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 700, 120)
    mel.connect_material_expressions(times, "", darker, "A")
    mel.connect_material_expressions(dark, "", darker, "B")
    mel.connect_material_property(darker, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(wet, "", unreal.MaterialProperty.MP_ROUGHNESS)


def _street_glow(mat):
    """A piece's own picture, with its bright parts lit: Mode 0 the yellow of a lit window (green minus blue), Mode 1
    a neon tube (its brightest channel). Above Threshold the texture's colour glows at Strength; the rest stays dark."""
    tex = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1000, 0)
    tex.set_editor_property("parameter_name", "Tex")
    mel.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    chans = []
    for k, ch in enumerate("rgb"):
        m = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -800, 200 + 60 * k)
        for c in "rgba":
            m.set_editor_property(c, c == ch)
        mel.connect_material_expressions(tex, "RGB", m, "")
        chans.append(m)
    r, g, b = chans
    yellow = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -620, 220)
    mel.connect_material_expressions(g, "", yellow, "A")
    mel.connect_material_expressions(b, "", yellow, "B")
    top = mel.create_material_expression(mat, unreal.MaterialExpressionMax, -620, 320)
    mel.connect_material_expressions(r, "", top, "A")
    mel.connect_material_expressions(g, "", top, "B")
    top2 = mel.create_material_expression(mat, unreal.MaterialExpressionMax, -500, 340)
    mel.connect_material_expressions(top, "", top2, "A")
    mel.connect_material_expressions(b, "", top2, "B")
    mode = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -620, 440)
    mode.set_editor_property("parameter_name", "Mode")
    key = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -380, 280)
    mel.connect_material_expressions(yellow, "", key, "A")
    mel.connect_material_expressions(top2, "", key, "B")
    mel.connect_material_expressions(mode, "", key, "Alpha")
    thresh = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -380, 440)
    thresh.set_editor_property("parameter_name", "Threshold")
    thresh.set_editor_property("default_value", 0.18)
    over = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -220, 300)
    mel.connect_material_expressions(key, "", over, "A")
    mel.connect_material_expressions(thresh, "", over, "B")
    soft = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, 300)
    soft.set_editor_property("const_b", 6.0)   # full glow 0.17 above the threshold
    mel.connect_material_expressions(over, "", soft, "A")
    sat = mel.create_material_expression(mat, unreal.MaterialExpressionSaturate, 20, 300)
    mel.connect_material_expressions(soft, "", sat, "")
    power = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, 20, 440)
    power.set_editor_property("parameter_name", "Strength")
    power.set_editor_property("default_value", 30.0)
    lit = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 160, 300)
    mel.connect_material_expressions(sat, "", lit, "A")
    mel.connect_material_expressions(power, "", lit, "B")
    emit = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 300, 200)
    mel.connect_material_expressions(tex, "RGB", emit, "A")
    mel.connect_material_expressions(lit, "", emit, "B")
    mel.connect_material_property(emit, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, 160, 520)
    rough.set_editor_property("r", 0.8)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)


def _street_texture_of(mesh):
    """The base colour picture the import gave a piece (its first material's base colour texture parameter)."""
    mi = mesh.get_material(0)
    if not isinstance(mi, unreal.MaterialInstance):
        return None
    for name in mel.get_texture_parameter_names(mi):
        low = str(name).lower()
        if "base" in low or "albedo" in low or "diffuse" in low:
            value = mel.get_material_instance_texture_parameter_value(mi, name)
            if value:
                return value
    return None


def build_street_lane():
    """The street the night opens on (claude-street2, Nov 15): Clyde off the bus at one end, his house closing the
    other, 104 m of terraces, lamps, a corner bar with three neon signs, the moon. Theme: the first take of his cut,
    the night the court never saw. Pieces: Rodin, fitted and laid out in Blender by claude-street
    (Handoff/street/build_street.py, street_layout.json: Unreal cm and yaw); here placed, lit and made solid."""
    if not (_os.path.exists(_STREET_JSON) and street_mesh("StBus")):
        return   # not imported (import_assets.py --only street): the night opens in the kitchen as before
    layout = _json.load(open(_STREET_JSON, encoding="utf-8"))
    # Nov 15, his play: "the positioning of the house, the way the house looks from the outside ... can be much better":
    # the road now stops at his gate, and his own house closes the street as the fire will find it (below). What stood
    # in its yard goes: the lone end house, the last lamps, walls, pole, tree and the parked car.
    END = STREET_END_X
    layout = [e for e in layout if not (e["piece"] == "StHomeEnd"
              or (e["x_cm"] > END - 50.0 and abs(e["y_cm"]) < 1000.0 and not e["piece"].startswith("StTerrace")))]
    meshes_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    ground_mat = street_material("M_StreetGround", _street_ground)
    glow_mat = street_material("M_StreetGlow", _street_glow)

    def instance_of(parent, name):
        path = "%s/%s" % (STREET_DIR, name)
        inst = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, STREET_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        inst.set_editor_property("parent", parent)
        return inst, path

    def ground_inst(name, tile, tint, rough):
        inst, path = instance_of(ground_mat, "MI_Ground_" + name)
        tex_path = "%s/Ground/T_Street_%s" % (STREET_DIR, name)
        if eal.does_asset_exist(tex_path):
            mel.set_material_instance_texture_parameter_value(inst, "Tex", eal.load_asset(tex_path))
        mel.set_material_instance_scalar_parameter_value(inst, "Tile", tile)
        mel.set_material_instance_vector_parameter_value(inst, "Tint", unreal.LinearColor(tint, tint, tint * 1.1, 1.0))
        mel.set_material_instance_scalar_parameter_value(inst, "Roughness", rough)
        eal.save_asset(path)
        return inst

    # wet after rain (his play, Nov 15: "the weather"): the lamps and the bar's neon lie in the road (0.45 and 0.6 before)
    asphalt = ground_inst("asphalt", 300.0, 0.30, 0.22)   # 0.16 before the grit and the puddles (Nov 15 evening)
    paving = ground_inst("paving", 120.0, 0.28, 0.32)
    soil = ground_inst("garden", 200.0, 0.55, 0.95)
    mel.set_material_instance_scalar_parameter_value(soil, "Puddles", 0.4)
    eal.save_asset(STREET_DIR + "/MI_Ground_garden")

    # the ground (the Blender reference's boxes, in Unreal cm: x along the street, y across it)
    def slab(label, x0, x1, y0, y1, top, mat):
        return box(label, STREET, ((x0 + x1) / 2.0, (y0 + y1) / 2.0, (top - 30.0) / 2.0), (x1 - x0, y1 - y0, top + 30.0), mat)

    L0, L1, ROAD, WALK = -1600.0, 11200.0, 360.0, 300.0
    slab("Street_Road", L0, END, -ROAD, ROAD, 0.0, asphalt)   # the road ends at his gate's pavement
    for s, tag in ((-1, "N"), (1, "S")):
        a, b = sorted((s * ROAD, s * (ROAD + WALK)))
        slab("Street_Walk_" + tag, L0, END, a, b, 14.0, paving)
        a, b = sorted((s * (ROAD + WALK), s * 1600.0))
        slab("Street_Gardens_" + tag, L0, L1, a, b, 5.0, soil)
    slab("Street_EndPaving", END, END + 300.0, -ROAD - WALK, ROAD + WALK, 14.0, paving)   # the pavement across the end
    slab("Street_Yard", END + 300.0, L1, -ROAD - WALK, ROAD + WALK, 5.0, soil)   # the front gardens of his terrace
    slab("Street_Far", -3500.0, 14000.0, -4500.0, 4500.0, -2.0, soil)   # under the back rows

    # the pieces
    glows = {}
    for index, e in enumerate(layout):
        piece = e["piece"]
        mesh = street_mesh(piece)
        if mesh is None:
            continue
        if piece in STREET_SOLID and meshes_sub.get_simple_collision_count(mesh) == 0:
            meshes_sub.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
            eal.save_loaded_asset(mesh)
        actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(STREET, e["x_cm"], e["y_cm"], e["z_cm"]), unreal.Rotator(0, 0, 0))
        # (the bus turned to face out of the street: it pulls away the way it came, his play, Nov 15 evening)
        actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=e["yaw_deg"] + STREET_YAW_FIX.get(piece, 0.0) + (180.0 if piece == "StBus" else 0.0)), False)
        actor.set_actor_label("Street_%s_%03d" % (piece, index))
        if piece == "StBus":
            actor.set_editor_property("tags", [unreal.Name("StreetBus")])
            actor.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        actor.set_actor_scale3d(unreal.Vector(*e["scale"]))
        comp = actor.static_mesh_component
        comp.set_static_mesh(mesh)
        if piece not in STREET_SOLID:
            comp.set_collision_profile_name("NoCollision")
        if piece in ("StreetLamp", "StLampB"):
            comp.set_editor_property("cast_shadow", False)
        if piece in STREET_GLOW:
            if piece not in glows:
                tex = _street_texture_of(mesh)
                glows[piece] = None
                if tex:
                    inst, path = instance_of(glow_mat, "MI_Glow_" + piece)
                    mode, threshold, strength = STREET_GLOW[piece]
                    mel.set_material_instance_texture_parameter_value(inst, "Tex", tex)
                    mel.set_material_instance_scalar_parameter_value(inst, "Mode", float(mode))
                    mel.set_material_instance_scalar_parameter_value(inst, "Threshold", threshold)
                    mel.set_material_instance_scalar_parameter_value(inst, "Strength", strength)
                    eal.save_asset(path)
                    glows[piece] = inst
            if glows[piece]:
                comp.set_material(0, glows[piece])

    # light: warm lamps at each lantern, the bar's three neons spilling their colours, a lit window at home, the bus
    # lit inside, and the moon low over the roofs at the far end (cool, from the sky's moon direction)
    warm = (1.0, 0.72, 0.42)
    for e in layout:
        if e["piece"] == "StreetLamp":   # in the lantern (the lamp's own mesh casts no shadow, so the glass lets it out)
            cool = (int(e["x_cm"]) // 1500) % 2 == 1   # every other lamp a cold white (his play, Nov 15 evening: "majority of the street is yellow lighting")
            lamp("Street_Lamp_%d" % int(e["x_cm"]), STREET, (e["x_cm"], e["y_cm"], STREET_LANTERN), STREET_LAMP_CD * (1.1 if cool else 1.0), (0.72, 0.84, 1.0) if cool else warm, 1700.0)
            box("Street_LampBulb_%d" % int(e["x_cm"]), STREET, (e["x_cm"], e["y_cm"], STREET_LANTERN - 6.0), (13, 13, 17), glow_cold if cool else glow_warm, mesh=SPHERE, shadow=False)   # the lantern's bulb (it looked hollow inside)
            kicker("Street_Kick_%d" % int(e["x_cm"]), STREET, (e["x_cm"], e["y_cm"] * 0.5, 330.0), 320.0, warm, 950.0)   # Clyde reads under each lamp
        elif e["piece"] == "StLampB":
            lamp("Street_LampB_%d" % int(e["x_cm"]), STREET, (e["x_cm"], e["y_cm"], 385.0), STREET_LAMP_CD * 1.15, warm, 1800.0)   # at its head (his play, Nov 15 evening: "some of the light sources don't match the lamp locations": it hung 1.9 m off, over the road)
    lamp("Street_NeonPink", STREET, (5410, 820, 280), 260.0, (1.0, 0.2, 0.6), 700.0, shadows=False)
    lamp("Street_ShopTeal", STREET, (3000, 930, 300), 240.0, (0.2, 0.85, 0.9), 900.0, shadows=False)   # the shut shop's sign, still lit (Nov 15 evening)
    lamp("Street_RedLamp", STREET, (6650, -900, 260), 200.0, (1.0, 0.18, 0.12), 800.0, shadows=False)   # a red lamp in a front window across the road
    lamp("Street_NeonBlue", STREET, (4950, 920, 440), 320.0, (0.2, 0.5, 1.0), 700.0, shadows=False)
    lamp("Street_NeonRed", STREET, (5080, 920, 330), 300.0, (1.0, 0.25, 0.1), 700.0, shadows=False)
    lamp("Street_BarWindows", STREET, (5050, 800, 160), 90.0, (1.0, 0.65, 0.25), 800.0, shadows=False)
    # his house closes the street as the fire scene will find it (FRONT, above): the same terrace with the same
    # neighbours and front garden, so the house he walks home to is the house that burns; its door where the walk ends
    # (FRONT's door is 367 cm in from its origin). No gate across the path: he walks in between the hedges.
    ox = STREET_DOOR_X - 367.0

    def home(label, at, yaw, name, solid=True, scale=None):
        return prop("Street_Home_" + label, STREET, (ox + at[0], at[1]), yaw, name, solid=solid, scale=scale)

    _home_house = home("House", (554, 0), 0, "HouseTerraced")
    if _home_house:
        _home_house.set_editor_property("tags", [unreal.Name("StreetHomeHouse")])   # the game lets him through it when his door opens
        home("House_Left", (554, -725), 0, "HouseTerraced")
        home("House_Right", (730, 792), 0, "HouseBay")
        for side, tag in ((-1, "L"), (1, "R")):
            for k, hx in enumerate((-670, -450, -230, -10)):
                home("Hedge_%s_%d" % (tag, k), (hx, side * 420), 0, "PrivetHedge")
            home("Bush_%s" % tag, (300, side * 207), 0, "PrivetBush", solid=False)
        home("Tree", (-420, 640), 30, "WinterTree", solid=False)
        home("Tree2", (-560, -620), -70, "WinterTree", solid=False, scale=(0.9, 0.9, 0.88))
        home("LampPost", (-420, -110), 0, "StreetLampT")
        home("Dustbin", (296, -330), 25, "Dustbin")
        home("Bicycle", (305, 300), 92, "BicycleT", solid=False)
        box("Street_HomePath", STREET, (ox - 330, 0, 6), (1240, 130, 2), paving)   # the street's own paving, not a gloss slab (Nov 15 evening)
        # his front door: the house kit's oak leaf over the one baked into the generated house (his play, Nov 15
        # evening: "the textures and model of the door look godawful")
        _leaf_path = "/Game/Props/House/SM_House_DoorLeaf/StaticMeshes/SM_House_DoorLeaf"
        if eal.does_asset_exist(_leaf_path):
            _leaf = actors.spawn_actor_from_class(unreal.StaticMeshActor, V(STREET, STREET_DOOR_X - 3.0, -52.0, 50.0), unreal.Rotator(0, 0, 0))
            _leaf.set_actor_label("Street_HomeDoorLeaf")
            _leaf.static_mesh_component.set_static_mesh(eal.load_asset(_leaf_path))
            _leaf.set_actor_scale3d(unreal.Vector(1.0, 0.765, 0.904))
            _leaf.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)   # it swings in on its hinge (its origin)
            _leaf.set_editor_property("tags", [unreal.Name("StreetDoorLeaf")])
            # behind it, the dark of the hall: the generated house's door is painted on its wall, so the open door shows
            # this black instead; and the step and the hall floor he walks on (the shell is let through when it opens)
            _dark = box("Street_HomeDoorDark", STREET, (STREET_DOOR_X - 14.0, 0, 50.0 + 108.0), (1, 104, 216), glow("DoorDark", (0.0, 0.0, 0.0), 0.0), shadow=False)   # unlit: the porch lamp lit a painted black to beige
            # his play, Nov 15 evening: "I open the door, there's a wall looking thing inside ... just give the house actual
            # walkable structure": a few metres of his own hall behind the door, papered and lit, that he walks into
            _hall_paper = paint("HallPaper", (0.07, 0.11, 0.07), 0.8)   # the hall inside is a dark green
            _hall_ceiling = paint("HallCeiling", (0.55, 0.52, 0.46), 0.9)
            for _tag, _side in (("L", -1), ("R", 1)):
                box("Street_HomeHall_%s" % _tag, STREET, (STREET_DOOR_X + 160.0, _side * 64.0, 170.0), (300, 6, 250), _hall_paper)
            box("Street_HomeHall_Ceiling", STREET, (STREET_DOOR_X + 160.0, 0, 294.0), (300, 134, 6), _hall_ceiling)
            box("Street_HomeHall_Floor", STREET, (STREET_DOOR_X + 160.0, 0, 49.0), (300, 134, 2), wood_dark)
            box("Street_HomeHall_Runner", STREET, (STREET_DOOR_X + 170.0, 0, 50.5), (280, 70, 1), rug, shadow=False)
            box("Street_HomeHall_End", STREET, (STREET_DOOR_X + 312.0, 0, 170.0), (6, 134, 250), _hall_paper)
            lamp("Street_HomeHall_Lamp", STREET, (STREET_DOOR_X + 200.0, 0, 270.0), 35.0, (1.0, 0.78, 0.5), 380.0, shadows=False)   # in front of the leaf's face (it is 18 cm deep)
            _dark.set_editor_property("tags", [unreal.Name("StreetDoorDark")])
            _dark.set_actor_hidden_in_game(True)   # shown when the door swings open (in front of the painted door)
            _step = box("Street_HomeStepRamp", STREET, (STREET_DOOR_X - 60.0, 0, 26.0), (130, 120, 4), black, rot=(20, 0, 0))   # pitched up toward the sill
            _step.set_actor_hidden_in_game(True)
            no_column(_step)
            _hall = box("Street_HomeHallFloor", STREET, (STREET_DOOR_X + 160.0, 0, 48.0), (320, 120, 4), black)
            _hall.set_actor_hidden_in_game(True)
            no_column(_hall)
        lamp("Street_HomeLamp", STREET, (ox - 420, -110, 355), STREET_LAMP_CD, warm, 1700.0)   # the garden's own lamp, as the street's
        lamp("Street_HomePorch", STREET, (ox + 300, 0, 245), 520.0, (1.0, 0.75, 0.45), 650.0)   # over his step: someone waited up
        # the front's brick, sills and hedges read from the gate (a dark terrace was a black wall in the mist)
        lamp("Street_HomeFill", STREET, (ox - 150, 60, 330), 260.0, (1.0, 0.8, 0.58), 900.0, shadows=False)
        lamp("Street_HomeNeighbour", STREET, (ox + 420, 792, 190), 170.0, (1.0, 0.78, 0.5), 620.0, shadows=False)   # the bay next door, a lamp still on
    else:   # the generated houses not imported: the porch light alone
        lamp("Street_HomePorch", STREET, (10120, 0, 260), 120.0, (1.0, 0.75, 0.45), 500.0)

    # the air (his play, Nov 15: "the weather, the wind, little particle effects"): a low mist over the street alone,
    # so the back rows fade into it instead of hanging as lit windows in the black, and the lamps stand in halos
    mist = actors.spawn_actor_from_class(unreal.LocalFogVolume, V(STREET, 5200, 0, 0), unreal.Rotator(0, 0, 0))
    mist.set_actor_label("Street_Mist")
    mist.set_actor_scale3d(unreal.Vector(STREET_MIST_SCALE[0], STREET_MIST_SCALE[1], STREET_MIST_SCALE[2]))
    mc_ = mist.get_component_by_class(unreal.LocalFogVolumeComponent)
    mc_.set_editor_property("radial_fog_extinction", STREET_MIST[0])
    mc_.set_editor_property("height_fog_extinction", STREET_MIST[1])
    mc_.set_editor_property("height_fog_falloff", STREET_MIST[2])
    mc_.set_editor_property("height_fog_offset", 0.0)
    mc_.set_editor_property("fog_albedo", unreal.LinearColor(0.62, 0.66, 0.74, 1.0))
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.PointLight) and (actor.get_actor_label().startswith("Street_Lamp") or actor.get_actor_label().startswith("Street_Home")):
            actor.get_component_by_class(unreal.LocalLightComponent).set_editor_property("volumetric_scattering_intensity", STREET_HALO)
    _bus = lamp("Street_BusInside", STREET, (-100, 190, 200), 220.0, (1.0, 0.85, 0.55), 800.0, shadows=False)
    # on the wet road its reflection stood as a white-hot blob at his side in the opening frame (Nov 15): the light stays,
    # its mirror image in the road goes down
    _bus.get_component_by_class(unreal.LocalLightComponent).set_editor_property("specular_scale", 0.12)
    # the shelter is lit (the opening frame: he steps off into its light, not into the dark)
    _shelter = lamp("Street_ShelterLight", STREET, (600, 500, 235), 420.0, (1.0, 0.88, 0.7), 1000.0)
    _shelter.get_component_by_class(unreal.LocalLightComponent).set_editor_property("specular_scale", 0.35)
    kicker("Street_Kick_Bus", STREET, (380, 380, 300), 260.0, (1.0, 0.85, 0.65), 700.0)
    moon_dir = (0.82, -0.38, 0.42)
    moon = actors.spawn_actor_from_class(unreal.DirectionalLight, V(STREET, 5000, 0, 3000),
                                         unreal.MathLibrary.make_rot_from_x(unreal.Vector(-moon_dir[0], -moon_dir[1], -moon_dir[2])))
    moon.set_actor_label("Street_Moon")
    mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    mc.set_editor_property("intensity", STREET_MOON_LUX)
    mc.set_editor_property("light_color", unreal.Color(r=185, g=198, b=232, a=255))   # cool, not blue: a blue pool on the wet road read as a stray light
    mc.set_editor_property("volumetric_scattering_intensity", 0.0)   # the air of every other set stays dark
    mc.set_editor_property("atmosphere_sun_light", False)
    channels = unreal.LightingChannels()   # the moon is the street's alone: channel 2, which only the street takes
    channels.set_editor_property("channel0", False)
    channels.set_editor_property("channel2", True)
    mc.set_editor_property("lighting_channels", channels)
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.StaticMeshActor) and actor.get_actor_label().startswith("Street_"):
            both = unreal.LightingChannels()   # the trees take the moon only: a lamp in a canopy turned it lime
            both.set_editor_property("channel0", "_StTreeStreet_" not in actor.get_actor_label())
            both.set_editor_property("channel2", True)
            actor.static_mesh_component.set_editor_property("lighting_channels", both)

    # the edges: nobody walks off the street (unseen walls at the gardens' backs and both ends)
    for label, centre, size in (("N", (4800, -1650, 200), (13000, 100, 400)), ("S", (4800, 1650, 200), (13000, 100, 400)),
                                ("W", (-1650, 0, 200), (100, 3300, 400)), ("E", (10750, 0, 200), (100, 3300, 400)),
                                ("Bus", (200, 0, 200), (100, 3300, 400)),   # his play, Nov 15 evening: "the player can walk around the bus or into the void behind it"
                                # and "more guardrails, I'm just able to walk into the darkness abyss": no further than the
                                # gardens' walls, and nothing past the line of the houses' fronts at the end
                                ("GardenN", (5160, -745, 200), (9920, 50, 400)), ("GardenS", (5160, 745, 200), (9920, 50, 400)),
                                ("HouseLine", (10400, 0, 200), (40, 3300, 400))):
        edge = box("Street_Edge_" + label, STREET, centre, size, PAINT, shadow=False)
        edge.set_actor_hidden_in_game(True)
        if label in ("Bus", "GardenN", "GardenS", "HouseLine"):
            no_column(edge)   # the camera passes it; only his feet are stopped

    # marks: off the bus (he faces up the street), and his door (the walk ends here and the night cuts in)
    mark("Mark_StreetBus", STREET, (330, 395, 14), -12)
    mark("Mark_StreetDoor", STREET, (STREET_DOOR_X, 0, 13), 0)
    # two drains in the gutters breathing steam into the lamplight (his play, Nov 15: "little particle effects")
    mark("Mark_StreetDrain_A", STREET, (2950, 330, 2), 0)
    mark("Mark_StreetDrain_B", STREET, (6350, -330, 2), 0)
    sky("Street", (STREET[0] + 5000, STREET[1], 0.0), moon=(moon_dir[0] * 6000, moon_dir[1] * 6000, moon_dir[2] * 6000), radius=9500.0)


build_street_lane()

# ------------------------------------------------------------------------------------------------ the look that holds across every cut
ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
ppv.set_actor_label("Look_Global")
ppv.set_editor_property("unbound", True)
s = ppv.get_editor_property("settings")


def setting(name, value):
    s.set_editor_property("override_" + name, True)
    s.set_editor_property(name, value)


# Fixed exposure: a film made of hard cuts must not let the eye adapt across them.
setting("auto_exposure_min_brightness", 5.0)
setting("auto_exposure_max_brightness", 5.0)
setting("motion_blur_amount", 0.0)
setting("film_grain_intensity", 0.32)
setting("vignette_intensity", 0.62)
setting("bloom_intensity", 0.85)
setting("color_contrast", unreal.Vector4(1.07, 1.07, 1.07, 1.0))
setting("color_saturation", unreal.Vector4(0.90, 0.90, 0.90, 1.0))
ppv.set_editor_property("settings", s)

# Air: light is seen where it passes. The fog has no light of its own, so the dark stays dark.
fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
fog.set_actor_label("Look_Air")
fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fc.set_editor_property("fog_density", 0.02)
fc.set_editor_property("fog_height_falloff", 0.001)
fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0, 0, 0, 1))
fc.set_editor_property("directional_inscattering_luminance", unreal.LinearColor(0, 0, 0, 1))
fc.set_editor_property("enable_volumetric_fog", True)
fc.set_editor_property("volumetric_fog_scattering_distribution", 0.6)
fc.set_editor_property("volumetric_fog_extinction_scale", 1.4)
fc.set_editor_property("volumetric_fog_distance", 7000.0)

# ------------------------------------------------------------------------------------------------ pose dummies (bake_poses.py photographs them)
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
