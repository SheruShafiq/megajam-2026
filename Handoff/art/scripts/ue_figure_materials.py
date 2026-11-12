# Editor Python (probe). ARGS: {"bodies": {"WifeV2": "/Game/Characters/WifeV2", "ProtagonistV1": "/Game/Characters/ProtagonistV1"},
#   "rim": [1, 1, 1], "rim_power": 3.0, "rim_strength": 2.5, "outline": [1, 1, 1], "outline_cm": 0.6, "outline_glow": 1.5}
# The figures' look in the engine, not in the texture: a glossy black body whose edges light up white from every side
# (a view-dependent rim: Fresnel), and an ink outline drawn around the silhouette (the inverted hull: the mesh pushed
# out along its normals, only its back faces drawn, as an overlay material).
#   M_FigureRim      opaque, lit: base colour from the body's own texture, emissive rim = Fresnel ^ power x colour
#   M_FigureOutline  masked, unlit, two-sided: world position offset = vertex normal x thickness; mask = back faces
# One instance of each per body (MI_<Body>_Rim with its texture, MI_<Body>_Outline), in /Game/Look/Figure.
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
reg = unreal.AssetRegistryHelpers.get_asset_registry()
DIR = "/Game/Look/Figure"


def fresh_material(name):
    path = DIR + "/" + name
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return AT.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())


def expr(m, cls, x, y):
    return MEL.create_material_expression(m, cls, x, y)


def scalar(m, name, value, x, y):
    e = expr(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", value)
    return e


def vector(m, name, rgb, x, y):
    e = expr(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    return e


# ---- the rim material
m = fresh_material("M_FigureRim")
m.set_editor_property("used_with_skeletal_mesh", True)
tex = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, -100)
tex.set_editor_property("parameter_name", "BaseTex")
MEL.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
fres = expr(m, unreal.MaterialExpressionFresnel, -700, 200)
pw = scalar(m, "RimPower", ARGS.get("rim_power", 3.0), -950, 260)
MEL.connect_material_expressions(pw, "", fres, "ExponentIn")
col = vector(m, "RimColor", ARGS.get("rim", [1, 1, 1]), -700, 400)
st = scalar(m, "RimStrength", ARGS.get("rim_strength", 2.5), -700, 520)
mul1 = expr(m, unreal.MaterialExpressionMultiply, -450, 250)
MEL.connect_material_expressions(fres, "", mul1, "A")
MEL.connect_material_expressions(col, "", mul1, "B")
mul2 = expr(m, unreal.MaterialExpressionMultiply, -250, 300)
MEL.connect_material_expressions(mul1, "", mul2, "A")
MEL.connect_material_expressions(st, "", mul2, "B")
MEL.connect_material_property(mul2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
rough = scalar(m, "Roughness", 0.3, -450, 50)
MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(m)

# ---- the outline material (inverted hull)
o = fresh_material("M_FigureOutline")
o.set_editor_property("used_with_skeletal_mesh", True)
o.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
o.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
o.set_editor_property("two_sided", True)
oc = vector(o, "OutlineColor", ARGS.get("outline", [1, 1, 1]), -600, -100)
og = scalar(o, "OutlineGlow", ARGS.get("outline_glow", 1.5), -600, 20)
om = expr(o, unreal.MaterialExpressionMultiply, -350, -60)
MEL.connect_material_expressions(oc, "", om, "A")
MEL.connect_material_expressions(og, "", om, "B")
MEL.connect_material_property(om, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
sign = expr(o, unreal.MaterialExpressionTwoSidedSign, -800, 200)
neg = expr(o, unreal.MaterialExpressionMultiply, -600, 200)
MEL.connect_material_expressions(sign, "", neg, "A")
neg.set_editor_property("const_b", -1.0)
sat = expr(o, unreal.MaterialExpressionSaturate, -400, 200)
MEL.connect_material_expressions(neg, "", sat, "")
MEL.connect_material_property(sat, "", unreal.MaterialProperty.MP_OPACITY_MASK)
nrm = expr(o, unreal.MaterialExpressionVertexNormalWS, -800, 400)
th = scalar(o, "OutlineCm", ARGS.get("outline_cm", 0.6), -800, 520)
wpo = expr(o, unreal.MaterialExpressionMultiply, -500, 450)
MEL.connect_material_expressions(nrm, "", wpo, "A")
MEL.connect_material_expressions(th, "", wpo, "B")
MEL.connect_material_property(wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(o)

def base_texture(mat):
    """The base colour texture an imported material uses (its texture parameters, or any texture it samples)."""
    if isinstance(mat, unreal.MaterialInstance):
        for tp in mat.get_editor_property("texture_parameter_values"):
            n = str(tp.parameter_info.name).lower()
            if "base" in n or "albedo" in n or "diffuse" in n or "color" in n:
                return tp.parameter_value
        tps = mat.get_editor_property("texture_parameter_values")
        if tps:
            return tps[0].parameter_value
    texs = unreal.MaterialEditingLibrary.get_used_textures(mat) if mat else []
    for t in texs:
        if "basecolor" in t.get_name().lower() or "base_color" in t.get_name().lower():
            return t
    return texs[0] if texs else None


made = {}
# ARGS["meshes"]: {label: skeletal mesh path}; every material slot gets its own rim instance carrying that slot's texture
for body, mesh_path in ARGS.get("meshes", {}).items():
    sk = EAL.load_asset(mesh_path)
    mats = list(sk.get_editor_property("materials"))
    slots = []
    for i, sm in enumerate(mats):
        orig = sm.get_editor_property("material_interface")
        slot = str(sm.get_editor_property("material_slot_name"))
        if orig is None or orig.get_path_name().startswith(DIR):
            # already ours (a second run): the importer's own material for this slot has the slot's name
            folder = mesh_path.rsplit("/", 3)[0]
            hits = [d for d in reg.get_assets_by_path(folder, recursive=True)
                    if str(d.asset_name) == slot and str(d.asset_class_path.asset_name) in ("MaterialInstanceConstant", "Material")]
            orig = EAL.load_asset(str(hits[0].package_name)) if hits else None
        name = "MI_%s_%d_Rim" % (body, i)
        path = DIR + "/" + name
        tex = base_texture(orig) if orig else None
        if tex is None and EAL.does_asset_exist(path):
            prev = EAL.load_asset(path)
            tex = MEL.get_material_instance_texture_parameter_value(prev, "BaseTex")
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
        mi = AT.create_asset(name, DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        if tex:
            MEL.set_material_instance_texture_parameter_value(mi, "BaseTex", tex)
        hint = ARGS.get("body_tex_hint", {}).get(body, "humanoid")
        if not (tex and hint in tex.get_name().lower()):      # clothes: a softer rim than the skin
            MEL.set_material_instance_scalar_parameter_value(mi, "RimStrength", ARGS.get("cloth_rim", 1.4))
        EAL.save_loaded_asset(mi)
        sm.set_editor_property("material_interface", mi)
        mats[i] = sm
        slots.append([slot, tex.get_name() if tex else None, name])
    sk.set_editor_property("materials", mats)
    EAL.save_loaded_asset(sk)
    oname = "MI_%s_Outline" % body
    opath = DIR + "/" + oname
    if EAL.does_asset_exist(opath):
        EAL.delete_asset(opath)
    omi = AT.create_asset(oname, DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(omi, o)
    EAL.save_loaded_asset(omi)
    made[body] = {"slots": slots, "outline": opath}
EAL.save_loaded_asset(m)
EAL.save_loaded_asset(o)
made
