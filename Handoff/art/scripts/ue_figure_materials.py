# Editor Python. Run: python tools/uemcp.py py Handoff/art/scripts/ue_figure_materials.py
# The figures' look in the engine (NOW.md B1; rewritten Nov 13 night for his note 19: "every character's materials matte
# and non-emissive, except the eyes, which glow very slightly; then the real-time outline on every body").
#   M_FigureMatte    opaque, lit, matte: base colour and normal from the body's own textures (set per slot at play by
#                    AACFighter::SetBody), roughness 0.85, no metal, low specular; the only light it gives is a faint
#                    glow in two small spheres round the eyes (EyeL, EyeR: world positions set each frame from the head).
#   M_FigureOutline  the ink line round the silhouette: the inverted hull (the mesh pushed out along its normals, only
#                    its back faces drawn), unlit, masked, two-sided; set as the body's overlay material.
# Both are parents only: the game makes one dynamic instance per slot and per body. Nothing here is per body.
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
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


def texture(m, name, x, y, normal=False):
    e = expr(m, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    e.set_editor_property("parameter_name", name)
    if normal:
        e.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        e.set_editor_property("texture", EAL.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    else:
        e.set_editor_property("texture", EAL.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    return e


# ---- the matte body
m = fresh_material("M_FigureMatte")
m.set_editor_property("used_with_skeletal_mesh", True)
base = texture(m, "BaseTex", -900, -200)
tint = vector(m, "Tint", [1, 1, 1], -900, -20)
# Nov 14, his note 3: the skin near black and light-absorbing, the whites still white: the darks crushed by a power curve
crush = expr(m, unreal.MaterialExpressionPower, -750, -200)
MEL.connect_material_expressions(base, "RGB", crush, "Base")
MEL.connect_material_expressions(scalar(m, "Crush", 1.0, -950, -60), "", crush, "Exp")
tinted = expr(m, unreal.MaterialExpressionMultiply, -600, -150)
MEL.connect_material_expressions(crush, "", tinted, "A")
MEL.connect_material_expressions(tint, "", tinted, "B")
# Nov 14, his notes 3 and 8: only the skin is ink. The skin is painted near black on these bodies (texture luminance
# 0.002-0.006, measured), the coats a dark grey above 0.006 (Nov 14 evening: a cut at 0.0055-0.008 ran through
# Clyde's coat and left it a patchwork of lit and black): below InkHi the colour goes to true black, so the skin
# takes no light; everything above keeps its own colour (the crush above now defaults to 1: no change).
lum = expr(m, unreal.MaterialExpressionDotProduct, -750, -360)
MEL.connect_material_expressions(base, "RGB", lum, "A")
weights = expr(m, unreal.MaterialExpressionConstant3Vector, -950, -420)
weights.set_editor_property("constant", unreal.LinearColor(0.2126, 0.7152, 0.0722, 1.0))
MEL.connect_material_expressions(weights, "", lum, "B")
keep = expr(m, unreal.MaterialExpressionSmoothStep, -560, -360)
MEL.connect_material_expressions(scalar(m, "InkLo", 0.0040, -760, -300), "", keep, "Min")
MEL.connect_material_expressions(scalar(m, "InkHi", 0.0056, -760, -240), "", keep, "Max")
MEL.connect_material_expressions(lum, "", keep, "Value")
inked = expr(m, unreal.MaterialExpressionMultiply, -420, -200)
MEL.connect_material_expressions(tinted, "", inked, "A")
MEL.connect_material_expressions(keep, "", inked, "B")
# Nov 14, his second play: "his clothing seems far too dark compared to the original". The coats are painted at about
# 1.2% albedo; what is not ink is lifted (ClothLift), the ink stays at zero.
# the lift is strong on the dark cloth and fades out by mid grey, so whites never blow out: 1 + ClothLift x (1 - lum x 6)
dark = expr(m, unreal.MaterialExpressionMultiply, -560, -60)
MEL.connect_material_expressions(lum, "", dark, "A")
dark.set_editor_property("const_b", 6.0)
dsat = expr(m, unreal.MaterialExpressionSaturate, -480, -60)
MEL.connect_material_expressions(dark, "", dsat, "")
dinv = expr(m, unreal.MaterialExpressionOneMinus, -420, -60)
MEL.connect_material_expressions(dsat, "", dinv, "")
amount = expr(m, unreal.MaterialExpressionMultiply, -360, -60)
MEL.connect_material_expressions(dinv, "", amount, "A")
MEL.connect_material_expressions(scalar(m, "ClothLift", 3.5, -480, 20), "", amount, "B")
factor = expr(m, unreal.MaterialExpressionAdd, -300, -60)
MEL.connect_material_expressions(amount, "", factor, "A")
factor.set_editor_property("const_b", 1.0)
lift = expr(m, unreal.MaterialExpressionMultiply, -300, -200)
MEL.connect_material_expressions(inked, "", lift, "A")
MEL.connect_material_expressions(factor, "", lift, "B")
MEL.connect_material_property(lift, "", unreal.MaterialProperty.MP_BASE_COLOR)
nrm = texture(m, "NormalTex", -900, 120, normal=True)
MEL.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)
MEL.connect_material_property(scalar(m, "Roughness", 1.0, -600, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
MEL.connect_material_property(scalar(m, "Metallic", 0.0, -600, 140), "", unreal.MaterialProperty.MP_METALLIC)
MEL.connect_material_property(scalar(m, "Specular", 0.0, -600, 220), "", unreal.MaterialProperty.MP_SPECULAR)
# the eyes: glow = base colour x EyeGlow inside a small sphere round each eye, soft at its edge
pos = expr(m, unreal.MaterialExpressionWorldPosition, -1400, 400)
radius = scalar(m, "EyeRadius", 1.4, -1400, 700)
soft = expr(m, unreal.MaterialExpressionMultiply, -1150, 720)
MEL.connect_material_expressions(radius, "", soft, "A")
soft.set_editor_property("const_b", 0.45)
masks = []
for i, side in enumerate(("EyeL", "EyeR")):
    eye = vector(m, side, [0, 0, -100000], -1400, 480 + i * 120)
    dist = expr(m, unreal.MaterialExpressionDistance, -1150, 450 + i * 120)
    MEL.connect_material_expressions(pos, "", dist, "A")
    MEL.connect_material_expressions(eye, "", dist, "B")
    step = expr(m, unreal.MaterialExpressionSmoothStep, -900, 450 + i * 120)
    MEL.connect_material_expressions(radius, "", step, "Min")
    MEL.connect_material_expressions(soft, "", step, "Max")
    MEL.connect_material_expressions(dist, "", step, "Value")
    masks.append(step)
both = expr(m, unreal.MaterialExpressionAdd, -700, 520)
MEL.connect_material_expressions(masks[0], "", both, "A")
MEL.connect_material_expressions(masks[1], "", both, "B")
glow = scalar(m, "EyeGlow", 60.0, -700, 640)
lit = expr(m, unreal.MaterialExpressionMultiply, -500, 520)
MEL.connect_material_expressions(both, "", lit, "A")
MEL.connect_material_expressions(glow, "", lit, "B")
emis = expr(m, unreal.MaterialExpressionMultiply, -300, 420)
MEL.connect_material_expressions(inked, "", emis, "A")   # only what is not ink can glow
MEL.connect_material_expressions(lit, "", emis, "B")
MEL.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# P7 (his yes, Nov 14, 22:45): Clyde's glove can be read. It is painted as dark as the skin, so the ink above takes it
# to true black on a black coat. A grey line on the edges of the fingers and the knuckles: where the surface turns
# away from the eye (1 - |N.V|, N with the normal map's own knuckles in it), only on the ink and only inside a sphere
# round each hand (HandL, HandR: world positions set each frame for Clyde's bodies alone; far away for everyone else,
# so nothing). In the base colour, so it takes the scene's light as the coat's seams do, and a little light of its own
# so it still reads in the dark at the film's exposure (mid grey at 5). GloveInk 0: none (ac.GloveInk).
hand_rad = scalar(m, "HandRadius", 11.0, -1400, 1100)
hand_soft = expr(m, unreal.MaterialExpressionMultiply, -1150, 1120)
MEL.connect_material_expressions(hand_rad, "", hand_soft, "A")
hand_soft.set_editor_property("const_b", 0.8)
gmasks = []
for i, side in enumerate(("HandL", "HandR")):
    hand = vector(m, side, [0, 0, -100000], -1400, 860 + i * 120)
    gdist = expr(m, unreal.MaterialExpressionDistance, -1150, 860 + i * 120)
    MEL.connect_material_expressions(pos, "", gdist, "A")
    MEL.connect_material_expressions(hand, "", gdist, "B")
    gstep = expr(m, unreal.MaterialExpressionSmoothStep, -900, 860 + i * 120)
    MEL.connect_material_expressions(hand_rad, "", gstep, "Min")
    MEL.connect_material_expressions(hand_soft, "", gstep, "Max")
    MEL.connect_material_expressions(gdist, "", gstep, "Value")
    gmasks.append(gstep)
gboth = expr(m, unreal.MaterialExpressionAdd, -700, 900)
MEL.connect_material_expressions(gmasks[0], "", gboth, "A")
MEL.connect_material_expressions(gmasks[1], "", gboth, "B")
ink_only = expr(m, unreal.MaterialExpressionOneMinus, -700, 1000)
MEL.connect_material_expressions(keep, "", ink_only, "")
pnorm = expr(m, unreal.MaterialExpressionPixelNormalWS, -1400, 1250)
camv = expr(m, unreal.MaterialExpressionCameraVectorWS, -1400, 1330)
facing = expr(m, unreal.MaterialExpressionDotProduct, -1150, 1260)
MEL.connect_material_expressions(pnorm, "", facing, "A")
MEL.connect_material_expressions(camv, "", facing, "B")
fabs = expr(m, unreal.MaterialExpressionAbs, -1000, 1260)
MEL.connect_material_expressions(facing, "", fabs, "")
away = expr(m, unreal.MaterialExpressionOneMinus, -880, 1260)
MEL.connect_material_expressions(fabs, "", away, "")
edge = expr(m, unreal.MaterialExpressionSmoothStep, -700, 1260)
MEL.connect_material_expressions(scalar(m, "GloveEdgeLo", 0.45, -900, 1340), "", edge, "Min")
MEL.connect_material_expressions(scalar(m, "GloveEdgeHi", 0.70, -900, 1400), "", edge, "Max")
MEL.connect_material_expressions(away, "", edge, "Value")
g1 = expr(m, unreal.MaterialExpressionMultiply, -520, 950)
MEL.connect_material_expressions(gboth, "", g1, "A")
MEL.connect_material_expressions(ink_only, "", g1, "B")
g2 = expr(m, unreal.MaterialExpressionMultiply, -420, 1050)
MEL.connect_material_expressions(g1, "", g2, "A")
MEL.connect_material_expressions(edge, "", g2, "B")
g3 = expr(m, unreal.MaterialExpressionMultiply, -320, 1050)
MEL.connect_material_expressions(g2, "", g3, "A")
MEL.connect_material_expressions(scalar(m, "GloveInk", 0.0, -520, 1150), "", g3, "B")
gline = expr(m, unreal.MaterialExpressionSaturate, -220, 1050)
MEL.connect_material_expressions(g3, "", gline, "")
gcol = vector(m, "GloveColor", [0.35, 0.35, 0.35], -520, 1230)
gbase = expr(m, unreal.MaterialExpressionLinearInterpolate, -100, -200)
MEL.connect_material_expressions(lift, "", gbase, "A")
MEL.connect_material_expressions(gcol, "", gbase, "B")
MEL.connect_material_expressions(gline, "", gbase, "Alpha")
MEL.connect_material_property(gbase, "", unreal.MaterialProperty.MP_BASE_COLOR)
gglow = expr(m, unreal.MaterialExpressionMultiply, -100, 1100)
MEL.connect_material_expressions(gline, "", gglow, "A")
MEL.connect_material_expressions(scalar(m, "GloveGlow", 6.0, -220, 1180), "", gglow, "B")
gemis = expr(m, unreal.MaterialExpressionMultiply, 0, 1100)
MEL.connect_material_expressions(gglow, "", gemis, "A")
MEL.connect_material_expressions(gcol, "", gemis, "B")
emis_all = expr(m, unreal.MaterialExpressionAdd, 100, 420)
MEL.connect_material_expressions(emis, "", emis_all, "A")
MEL.connect_material_expressions(gemis, "", emis_all, "B")
MEL.connect_material_property(emis_all, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(m)
EAL.save_loaded_asset(m)

# ---- the outline (inverted hull)
o = fresh_material("M_FigureOutline")
o.set_editor_property("used_with_skeletal_mesh", True)
o.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
o.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
o.set_editor_property("two_sided", True)
oc = vector(o, "OutlineColor", [0.012, 0.010, 0.010], -600, -100)
og = scalar(o, "OutlineGlow", 1.0, -600, 20)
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
onrm = expr(o, unreal.MaterialExpressionVertexNormalWS, -800, 400)
th = scalar(o, "OutlineCm", 0.45, -800, 520)
wpo = expr(o, unreal.MaterialExpressionMultiply, -500, 450)
MEL.connect_material_expressions(onrm, "", wpo, "A")
MEL.connect_material_expressions(th, "", wpo, "B")
MEL.connect_material_property(wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
MEL.recompile_material(o)
EAL.save_loaded_asset(o)
[DIR + "/M_FigureMatte", DIR + "/M_FigureOutline"]
