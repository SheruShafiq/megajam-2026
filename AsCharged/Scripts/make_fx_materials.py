"""Runs inside the editor (python tools/uemcp.py py AsCharged/Scripts/make_fx_materials.py); make_fx.py runs it first.

The sprite materials of the particle effects. Each takes its strength and tint from the particle.
  /Game/FX/T_FXNoise  tiling noise, made by make_fx.py with numpy (red: soft clouds, green: finer grain)
  /Game/FX/M_FXAdd    a soft round dab that adds its light: ember, spark, muzzle flash, the glow at a fire's foot
  /Game/FX/M_FXFlame  a tongue of flame: a teardrop worn away by noise that climbs; the older the particle, the
                      more is worn away, so a flame thins into wisps instead of fading like a lamp. Its colour runs
                      deep red, orange, gold by how thick and low the flame is; the particle gives the strength
  /Game/FX/M_FXSmoke  a billow that lies over the picture: a dab broken up by slow noise
  /Game/FX/M_FXBeam   the bullet's line (a ribbon): a hard bright core in a faint sleeve
  /Game/FX/M_FXDrop   a small round drop that covers what is behind it (blood): a firm dab, alpha blended
  /Game/FX/M_FXFlameBook  a flame played from a flipbook (T_Flame_8x8, simulated by fx_sim.py): the engine's
                      sub-image node blends one frame into the next; the particle gives strength (RGB) and cover (A)
The noise is read in world space, so neighbouring sprites share one moving pattern and read as one fire.
Written during the jam (2026-11-12).
"""
import os

import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
FOLDER = "/Game/FX"
NOISE_FILE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "FX", "T_FXNoise.png")

FLAME = """
float v = 1.0 - UV.y;                                  // 0 at the foot of the sprite, 1 at its tip (checked on frames)
float2 n = float2(P.x + P.y, P.z) * 0.0075;
float a = Texture2DSample(Tex, TexSampler, n * float2(1.0, 0.5) + float2(0.0, -T * 0.8)).r;
float b = Texture2DSample(Tex, TexSampler, n * 2.6 + float2(T * 0.11, -T * 1.5)).g;
// The noise bends the tongue rather than eating holes in it: it sways more the higher it goes, and since the
// noise climbs, the bends climb. (Noise used only to wear the shape away gave a solid mass with a ragged top.)
float x = UV.x - 0.5 + (a - 0.5) * 0.36 * v;
// A flame is as tall as it is alive: it leaps up when born and sinks as it dies, so at any moment the fire is
// tongues of every height. (All at one height, 25 of them made a flat-topped wedge.)
float h = v / (0.35 + 0.65 * Life);
float width = 0.44 * pow(saturate(1.0 - h), 0.8) * (0.6 + 0.4 * Life);   // rounded at the foot, a point at the tip
float body = saturate(1.0 - abs(x) / max(width, 0.001)) * saturate(v * 9.0);
body *= saturate((1.0 - h) * 10.0);   // nothing above the tip: a tongue of no width still drew a hairline up its middle
float soft =saturate(body * (0.55 + 0.9 * b) - 0.16 - (1.0 - Life) * 0.4);
float f = saturate(soft * 3.0);
float heat = saturate(soft * 1.7) * (1.0 - 0.7 * saturate(h));            // hottest where the flame is thick and low
float3 c = lerp(float3(1.0, 0.14, 0.02), float3(1.0, 0.38, 0.05), saturate(heat * 2.4));   // deep red to orange
c = lerp(c, float3(1.0, 0.70, 0.25), saturate(heat * 3.0 - 1.5));                          // to gold at the heart
// Light times strength, and how much of the picture behind is covered: thin flame only adds its light
// (it can never darken a pale wall), thick flame covers what is behind it (stacked tongues cannot sum to white).
return float4(c * f, f * f * 0.85);
"""

SMOKE = """
float dab = saturate(1.0 - length(UV - 0.5) * 2.0);
float2 n = float2(P.x + P.y, P.z) * 0.0032;
float a = Texture2DSample(Tex, TexSampler, n + float2(0.0, -T * 0.22)).r;
float b = Texture2DSample(Tex, TexSampler, n * 2.7 + float2(T * 0.04, -T * 0.36)).g;
float f = saturate(pow(dab, 1.25) * (0.22 + 1.5 * a * (0.5 + b)) * 1.5 - 0.10) * Life;
return float4(f, f, f, f);   // the same blend as the flame: colour already weighed by cover
"""


BEAM = """
float across = 1.0 - abs(UV.y * 2.0 - 1.0);            // 1 on the centre line of the ribbon, 0 at its edges
float f = (pow(across, 6.0) + 0.16 * across * across) * Life;   // a hard bright core in a faint sleeve
return float4(f, f, f, f);
"""


def import_picture(filename, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", FOLDER)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    texture = eal.load_asset(FOLDER + "/" + name)
    if not texture:
        raise RuntimeError(name + " did not import from " + filename)
    return texture


def book(name, picture, cover=0.9):
    """A sprite that plays a simulated flipbook (8 by 8 frames). The particle's frame is set in Niagara (the
    engine's SubUV Animation module); the sub-image node here blends the two frames either side of it, so
    64 frames play smoothly over a second or two. Light is weighed by cover (alpha composite): the thin edge of
    a flame adds its glow, the thick core covers what is behind it."""
    texture = import_picture(os.path.join(os.path.dirname(NOISE_FILE), picture + ".png"), picture)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    eal.save_asset(FOLDER + "/" + picture)
    mat, path = begin(name, unreal.BlendMode.BLEND_ALPHA_COMPOSITE)
    sub = mel.create_material_expression(mat, unreal.MaterialExpressionParticleSubUV, -700, 0)
    sub.set_editor_property("texture", texture)
    sub.set_editor_property("blend", True)
    colour = mel.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -700, 300)
    alpha = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, 200)
    mel.connect_material_expressions(sub, "A", alpha, "A")
    mel.connect_material_expressions(colour, "A", alpha, "B")
    lit = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, 0)
    mel.connect_material_expressions(sub, "RGB", lit, "A")
    mel.connect_material_expressions(colour, "RGB", lit, "B")
    light = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 0)
    mel.connect_material_expressions(lit, "", light, "A")
    mel.connect_material_expressions(alpha, "", light, "B")
    covered = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 200)
    covered.set_editor_property("const_b", cover)
    mel.connect_material_expressions(alpha, "", covered, "A")
    mel.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(covered, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


def noise_texture():
    """Bring the noise picture in (or again, if make_fx.py has just rewritten it)."""
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", NOISE_FILE)
    task.set_editor_property("destination_path", FOLDER)
    task.set_editor_property("destination_name", "T_FXNoise")
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    texture = eal.load_asset(FOLDER + "/T_FXNoise")
    if not texture:
        raise RuntimeError("the noise texture did not import from " + NOISE_FILE)
    texture.set_editor_property("srgb", False)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    eal.save_asset(FOLDER + "/T_FXNoise")
    return texture


def begin(name, blend):
    path = FOLDER + "/" + name
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_niagara_sprites", True)
    return mat, path


def dab(name, blend, falloff):
    mat, path = begin(name, blend)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    middle = mel.create_material_expression(mat, unreal.MaterialExpressionConstant2Vector, -900, 140)
    middle.set_editor_property("r", 0.5)
    middle.set_editor_property("g", 0.5)
    # A soft round dab: bright in the middle, gone at the rim. The engine's own sphere mask, in the sprite's UV square.
    mask = mel.create_material_expression(mat, unreal.MaterialExpressionSphereMask, -650, 0)
    mask.set_editor_property("attenuation_radius", 0.5)
    mask.set_editor_property("hardness_percent", 0.0)
    mel.connect_material_expressions(uv, "", mask, "A")
    mel.connect_material_expressions(middle, "", mask, "B")
    soft = mel.create_material_expression(mat, unreal.MaterialExpressionPower, -450, 0)
    soft.set_editor_property("const_exponent", falloff)
    mel.connect_material_expressions(mask, "", soft, "Base")
    colour = mel.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -650, 260)
    alpha = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, 200)
    mel.connect_material_expressions(soft, "", alpha, "A")
    mel.connect_material_expressions(colour, "A", alpha, "B")
    light = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 0)
    mel.connect_material_expressions(colour, "RGB", light, "A")
    mel.connect_material_expressions(alpha, "", light, "B")
    mel.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


def shaped(name, blend, code, texture, ribbon=False):
    """A sprite whose shape is written out (above) and worn by the noise. The code gives back (rgb, strength).
    ribbon: the material is for a ribbon (the bullet's line), whose V runs across its width."""
    mat, path = begin(name, blend)
    if ribbon:
        mat.set_editor_property("used_with_niagara_ribbons", True)
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -500, 0)
    node.set_editor_property("code", code.strip())
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    pins = []
    for pin in ("UV", "P", "T", "Life", "Tex"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", pin)
        pins.append(item)
    node.set_editor_property("inputs", pins)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, -200)
    where = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, -80)
    clock = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -900, 40)
    colour = mel.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -900, 160)
    picture = mel.create_material_expression(mat, unreal.MaterialExpressionTextureObject, -900, 340)
    picture.set_editor_property("texture", texture)
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_expressions(uv, "", node, "UV")
    mel.connect_material_expressions(where, "", node, "P")
    mel.connect_material_expressions(clock, "", node, "T")
    mel.connect_material_expressions(colour, "A", node, "Life")
    mel.connect_material_expressions(picture, "", node, "Tex")
    rgb = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -250, -60)
    for channel, on in (("r", True), ("g", True), ("b", True), ("a", False)):
        rgb.set_editor_property(channel, on)
    mel.connect_material_expressions(node, "", rgb, "")
    strength = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -250, 120)
    for channel, on in (("r", False), ("g", False), ("b", False), ("a", True)):
        strength.set_editor_property(channel, on)
    mel.connect_material_expressions(node, "", strength, "")
    light = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -50, -60)
    mel.connect_material_expressions(rgb, "", light, "A")
    mel.connect_material_expressions(colour, "RGB", light, "B")
    mel.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(strength, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


def stain(name, picture):
    """A few drops of blood on the floor where a blow landed (Nov 13, the human: "would be nice if blood dropped on
    floor too"). A decal, not a particle: it lies on whatever floor is there. The game fades it out within three
    seconds (rated for teens: brief, nothing stays). Its edge is the noise picture cut by a soft disc, so no two
    look alike; each spawn turns it."""
    path = FOLDER + "/" + name
    mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1100, 0)
    grain = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -850, 0)
    grain.set_editor_property("texture", picture)
    grain.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_expressions(uv, "", grain, "UVs")
    middle = mel.create_material_expression(mat, unreal.MaterialExpressionConstant2Vector, -1100, 200)
    middle.set_editor_property("r", 0.5)
    middle.set_editor_property("g", 0.5)
    disc = mel.create_material_expression(mat, unreal.MaterialExpressionSphereMask, -850, 220)
    disc.set_editor_property("attenuation_radius", 0.5)
    disc.set_editor_property("hardness_percent", 0.0)
    mel.connect_material_expressions(uv, "", disc, "A")
    mel.connect_material_expressions(middle, "", disc, "B")
    both = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, 100)
    mel.connect_material_expressions(grain, "R", both, "A")
    mel.connect_material_expressions(disc, "", both, "B")
    # Splashes, not a soft blot: only the strong parts of noise-times-disc are kept, with a firm edge.
    cut = mel.create_material_expression(mat, unreal.MaterialExpressionSmoothStep, -400, 100)
    lo = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -600, 250)
    lo.set_editor_property("r", 0.30)
    hi = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -600, 320)
    hi.set_editor_property("r", 0.38)
    mel.connect_material_expressions(lo, "", cut, "Min")
    mel.connect_material_expressions(hi, "", cut, "Max")
    mel.connect_material_expressions(both, "", cut, "Value")
    life = mel.create_material_expression(mat, unreal.MaterialExpressionDecalLifetimeOpacity, -400, 300)
    fade = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 150)
    mel.connect_material_expressions(cut, "", fade, "A")
    mel.connect_material_expressions(life, "", fade, "B")
    red = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -200, -100)
    red.set_editor_property("constant", unreal.LinearColor(0.16, 0.004, 0.003, 1.0))
    wet = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -200, 0)
    wet.set_editor_property("r", 0.12)
    mel.connect_material_property(red, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(wet, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(fade, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


BENT = """
float2 d = UV - 0.5;
float r = length(d) * 2.0;                       // 0 at the middle, 1 at the sprite's rim
float at = 0.25 + 0.68 * (1.0 - Life);           // the ring opens as the particle ages (Life: 1 at birth, 0 at death)
float ring = saturate(1.0 - abs(r - at) / 0.14);
ring *= ring * saturate((1.0 - r) * 8.0);        // nothing at the sprite's edge
float2 dir = d / max(length(d), 1e-4);
return float3(dir * ring * Strength * Life, 0.0);
"""


def bent_air(name):
    """L1 (Nov 15): the ring of bent air where the knife meets the bullet. Draws nothing of its own: the picture behind
    is pushed outward across a thin ring (refraction as a screen offset), as much as the particle's alpha says."""
    mat, path = begin(name, unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("refraction_method", unreal.RefractionMode.RM_2D_OFFSET)
    node = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -500, 0)
    node.set_editor_property("code", BENT.strip())
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for pin in ("UV", "Life", "Strength"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", pin)
        pins.append(item)
    node.set_editor_property("inputs", pins)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, -100)
    colour = mel.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -900, 60)
    strength = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -900, 220)
    strength.set_editor_property("parameter_name", "Strength")
    strength.set_editor_property("default_value", 0.06)
    mel.connect_material_expressions(uv, "", node, "UV")
    mel.connect_material_expressions(colour, "A", node, "Life")
    mel.connect_material_expressions(strength, "", node, "Strength")
    offset = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -250, 0)
    for channel, on in (("r", True), ("g", True), ("b", False), ("a", False)):
        offset.set_editor_property(channel, on)
    mel.connect_material_expressions(node, "", offset, "")
    mel.connect_material_property(offset, "", unreal.MaterialProperty.MP_REFRACTION)
    zero = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -250, 200)
    zero.set_editor_property("r", 0.0)
    mel.connect_material_property(zero, "", unreal.MaterialProperty.MP_OPACITY)
    black = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -250, 300)
    mel.connect_material_property(black, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


def dust(name):
    """L2 (Nov 15): a mote of dust, lit by the room's lights (a translucent surface, not light of its own), so it is seen
    only where a light passes through the air: in the moon's shafts at the windows. The particle gives its cover."""
    mat, path = begin(name, unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    middle = mel.create_material_expression(mat, unreal.MaterialExpressionConstant2Vector, -900, 140)
    middle.set_editor_property("r", 0.5)
    middle.set_editor_property("g", 0.5)
    mask = mel.create_material_expression(mat, unreal.MaterialExpressionSphereMask, -650, 0)
    mask.set_editor_property("attenuation_radius", 0.5)
    mask.set_editor_property("hardness_percent", 30.0)
    mel.connect_material_expressions(uv, "", mask, "A")
    mel.connect_material_expressions(middle, "", mask, "B")
    colour = mel.create_material_expression(mat, unreal.MaterialExpressionParticleColor, -650, 260)
    cover = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, 200)
    mel.connect_material_expressions(mask, "", cover, "A")
    mel.connect_material_expressions(colour, "A", cover, "B")
    pale = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -350, -100)
    pale.set_editor_property("constant", unreal.LinearColor(0.85, 0.85, 0.82, 1.0))
    mel.connect_material_property(pale, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(cover, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mat)
    eal.save_asset(path)
    return path


noise = noise_texture()
made = [dab("M_FXAdd", unreal.BlendMode.BLEND_ADDITIVE, 1.6),
        bent_air("M_FXBentAir"),
        dust("M_FXDust"),
        # Laid over the picture with their light already weighed (alpha composite), not simply added to it:
        # stacked additive tongues summed to a white cloud.
        shaped("M_FXFlame", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, FLAME, noise),
        shaped("M_FXSmoke", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, SMOKE, noise),
        shaped("M_FXBeam", unreal.BlendMode.BLEND_ADDITIVE, BEAM, noise, ribbon=True),
        book("M_FXFlameBook", "T_Flame_8x8"),
        # Blood must be able to darken what it passes over: added light can only brighten.
        dab("M_FXDrop", unreal.BlendMode.BLEND_TRANSLUCENT, 0.35),
        stain("M_FXBloodStain", noise)]
made
