"""The 141's black and white (his play, Nov 14 night: "can we make this scene black and white? And the only color is
the blood in red"). Two assets in /Game/Charge, built by script like everything else in the game:

  python Handoff/charge/make_charge_look.py

- NS_ChargeBlood: the game's blood (make_fx.py's blood(), same shape and timing, more of it), drawn in a key green
  nothing else in the hall has.
- M_ChargeMono: a post-process for the scene: every pixel to grey (a little contrast), except the key green, which
  becomes blood red. The HUD is drawn after it and keeps its own colours.

The charge spawns the one and turns the other on (ac.ChargeMono). Written during the jam (2026-11-14, claude-charge).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "AsCharged", "Scripts"))
import make_fx as fx  # noqa: E402
from fx_lib import call, py, ref  # noqa: E402

DROP = "/Game/FX/M_FXDrop.M_FXDrop"
KEY = "float3(0.25, 6.0, 0.25)"        # the key: pure green, bright (the post-process makes it red)
KEY_MIST = "float3(0.2, 4.0, 0.2)"


def new_charge_system(name):
    path = "/Game/Charge/%s.%s" % (name, name)
    check = os.path.join(HERE, "_has_asset.py")
    with open(check, "w", encoding="utf8") as handle:
        handle.write("import unreal\nunreal.EditorAssetLibrary.does_asset_exist('/Game/Charge/%s')\n" % name)
    exists = str(py(check)).strip().lower().startswith("true")
    os.remove(check)
    if not exists:
        call("CreateNiagaraSystem", {"assetName": name, "assetPath": "/Game/Charge", "templateSystem": ref(fx.TEMPLATE)})
    for emitter in call("GetSystemSummary", {"system": ref(path)})["emitters"]:
        call("RemoveEmitter", {"emitterRef": fx.stack(path, emitter["emitterName"])})
    return path


def charge_blood():
    """make_fx's blood, in the key green, the drops a little larger (rated for teens as before: brief, nothing stays)."""
    system = new_charge_system("NS_ChargeBlood")
    fx.user(system, Count=12, Speed=320.0)
    age = fx.AGE
    fx.burst(system, "Drops", count="User.Count * 1.5", life=(0.35, 0.75), size=((3.5, 8.0), (6.5, 16.0)),
             speed=("User.Speed * 0.5", "User.Speed * 1.5"), cone=30, gravity=-980, drag=1.0,
             rgb=KEY, alpha="saturate((1.0 - %s) * 3.0)" % age, material=DROP, stretch=True, sorted_=True)
    fx.burst(system, "Beads", count="max(User.Count / 2, 3)", life=(0.4, 0.85), size=((3.0, 3.0), (5.5, 5.5)),
             speed=("User.Speed * 0.2", "User.Speed * 0.6"), cone=50, gravity=-980, drag=1.0,
             rgb=KEY, alpha="saturate((1.0 - %s) * 3.0)" % age, material=DROP, sorted_=True)
    fx.burst(system, "Mist", count=6, life=(0.3, 0.6), size=((34, 34), (70, 70)), speed=("User.Speed * 0.15", "User.Speed * 0.45"),
             cone=35, gravity=-60, drag=4.0, rgb=KEY_MIST,
             alpha="0.6 * saturate(%s * 12.0) * saturate(1.0 - %s)" % (age, age), material=fx.SMOKE, sorted_=True)
    return system


MONO = r'''
import unreal
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
path = "/Game/Charge/M_ChargeMono"
mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset("M_ChargeMono", "/Game/Charge", unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
for name in ("BL_SCENE_COLOR_AFTER_TONEMAPPING", "BL_AFTER_TONEMAPPING"):
    if hasattr(unreal.BlendableLocation, name):
        mat.set_editor_property("blendable_location", getattr(unreal.BlendableLocation, name))
        break
scene = mel.create_material_expression(mat, unreal.MaterialExpressionSceneTexture, -700, 0)
scene.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
code = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -350, 0)
code.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
ci = unreal.CustomInput()
ci.set_editor_property("input_name", "C")
code.set_editor_property("inputs", [ci])
code.set_editor_property("code", """
float3 c = C.rgb;
float key = saturate((c.g - max(c.r, c.b)) * 5.0);          // the key green: the blood
// The hall is lit almost all in red, and red counts for little in a plain grey (the first try was nearly black):
// the grey leans on each pixel's brightest channel, so a red-lit wall keeps the brightness it had.
float lum = dot(c, float3(0.299, 0.587, 0.114));
float l = lerp(lum, max(c.r, max(c.g, c.b)), 0.75);
l = saturate((l - 0.5) * 1.15 + 0.5);                      // a little contrast in the grey
float3 blood = float3(1.0, 0.035, 0.03) * saturate(c.g * 1.05);
return lerp(float3(l, l, l), blood, key);
""")
mel.connect_material_expressions(scene, "Color", code, "C")
mel.connect_material_property(code, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
eal.save_asset(path)
str(mat.get_editor_property("blendable_location"))
'''


STAIN = r'''
import unreal
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
path = "/Game/Charge/M_ChargeStain"
mat = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset("M_ChargeStain", "/Game/Charge", unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
picture = eal.load_asset("/Game/FX/T_FXNoise")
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
disc.set_editor_property("hardness_percent", 35.0)
mel.connect_material_expressions(uv, "", disc, "A")
mel.connect_material_expressions(middle, "", disc, "B")
both = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -600, 100)
mel.connect_material_expressions(grain, "R", both, "A")
mel.connect_material_expressions(disc, "", both, "B")
cut = mel.create_material_expression(mat, unreal.MaterialExpressionSmoothStep, -400, 100)
lo = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -600, 250)
lo.set_editor_property("r", 0.22)
hi = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -600, 320)
hi.set_editor_property("r", 0.30)
mel.connect_material_expressions(lo, "", cut, "Min")
mel.connect_material_expressions(hi, "", cut, "Max")
mel.connect_material_expressions(both, "", cut, "Value")
life = mel.create_material_expression(mat, unreal.MaterialExpressionDecalLifetimeOpacity, -400, 300)
fade = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 150)
mel.connect_material_expressions(cut, "", fade, "A")
mel.connect_material_expressions(life, "", fade, "B")
tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -200, -100)
tint.set_editor_property("parameter_name", "Blood")
tint.set_editor_property("default_value", unreal.LinearColor(0.0, 3.0, 0.0, 1.0))
mel.connect_material_property(tint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.connect_material_property(fade, "", unreal.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat)
eal.save_asset(path)
"saved"
'''


if __name__ == "__main__":
    mono = os.path.join(HERE, "_make_mono.py")
    with open(mono, "w", encoding="utf8") as handle:
        handle.write(MONO)
    print("M_ChargeMono:", py(mono))
    os.remove(mono)
    # The floor's stains (his play: "the blood to like drop on the ground and stay and bleed around"): a decal in the
    # key green for the black and white (the charge sets it dark red in colour), faded by the charge (rated for teens).
    with open(mono, "w", encoding="utf8") as handle:
        handle.write(STAIN)
    print("M_ChargeStain:", py(mono))
    os.remove(mono)
    made = charge_blood()
    state = call("GetSystemCompileState", {"system": ref(made)})
    errors = [i for i in call("GetStackIssues", {"system": ref(made)})["issues"] if i["severity"] != "Info"]
    print("NS_ChargeBlood ->", made, state.get("aggregateStatus"), "errors:", [e["shortDescription"] for e in errors])
    save = os.path.join(HERE, "_save.py")
    with open(save, "w", encoding="utf8") as handle:
        handle.write("import unreal\nunreal.EditorAssetLibrary.save_asset('/Game/Charge/NS_ChargeBlood')\n")
    print("saved:", py(save))
    os.remove(save)
