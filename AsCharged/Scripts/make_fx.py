"""Build the game's particle effects (Niagara) from nothing, through the editor's Niagara toolset.

    python AsCharged/Scripts/make_fx.py [--only fire]

Like the sets, the effects are built by script and can be rebuilt at any time. Each system starts from an
engine template, has its template emitters removed, and gets its own emitters (each begun from the engine's
"Fountain" emitter: spawn rate, a cone of velocity, gravity, drag, colour over life) with every value set here.
Written during the jam (2026-11-12), after the first fire (cones moved by code) was rightly thrown out.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fx_lib import call, colour, f, hlsl, py, ref, set_input, stack, v2, v3  # noqa: E402

FOUNTAIN = "/Niagara/DefaultAssets/Templates/Emitters/Fountain.Fountain"
TEMPLATE = "/Niagara/DefaultAssets/Templates/Systems/DirectionalBurst.DirectionalBurst"
SPRITES = "/Script/Niagara.NiagaraSpriteRendererProperties"
ADD = "/Game/FX/M_FXAdd.M_FXAdd"
FLAME = "/Game/FX/M_FXFlame.M_FXFlame"
SMOKE = "/Game/FX/M_FXSmoke.M_FXSmoke"
AGE = "Particles.NormalizedAge"
NOISE_FILE = os.path.join(os.path.dirname(HERE), "SourceArt", "FX", "T_FXNoise.png")


def noise_png(size=256, seed=1112):
    """The noise the flame and smoke materials are worn by: a picture that tiles without a seam, written with
    numpy (no download, no generator). Random phases with a falling spectrum, turned back into a picture:
    red is soft cloud, green is finer grain, blue is finer still."""
    import numpy
    from PIL import Image
    rng = numpy.random.default_rng(seed)
    fy = numpy.fft.fftfreq(size)[:, None] * size
    fx = numpy.fft.fftfreq(size)[None, :] * size
    radius = numpy.sqrt(fx * fx + fy * fy)
    radius[0, 0] = 1.0
    layers = []
    for slope, lowest in ((2.2, 2.0), (1.6, 5.0), (1.2, 10.0)):
        spectrum = rng.normal(size=(size, size)) + 1j * rng.normal(size=(size, size))
        spectrum *= radius ** -slope
        spectrum[radius < lowest] = 0.0   # no slow drift across the whole tile: every part of it has cloud and gap
        field = numpy.real(numpy.fft.ifft2(spectrum))
        low, high = numpy.percentile(field, [2, 98])
        layers.append(numpy.clip((field - low) / (high - low), 0.0, 1.0))
    os.makedirs(os.path.dirname(NOISE_FILE), exist_ok=True)
    Image.fromarray((numpy.dstack(layers) * 255.0 + 0.5).astype("uint8"), "RGB").save(NOISE_FILE)
    return NOISE_FILE


def enum(path, name):
    return {"struct": ref("/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"), "value": {"enum": ref(path), "enumName": name}}


def new_system(name):
    """The system by this name with no emitters in it: made if it is not there, emptied if it is.
    Never deleted: a class that uses the system (the fire actor) holds it, and deleting a held asset
    brought the editor down with an assertion (Nov 12)."""
    path = "/Game/FX/%s.%s" % (name, name)
    check = os.path.join(HERE, "_has_asset.py")
    with open(check, "w", encoding="utf8") as handle:
        handle.write("import unreal\nunreal.EditorAssetLibrary.does_asset_exist('/Game/FX/%s')\n" % name)
    exists = str(py(check)).strip().lower().startswith("true")
    os.remove(check)
    if not exists:
        call("CreateNiagaraSystem", {"assetName": name, "assetPath": "/Game/FX", "templateSystem": ref(TEMPLATE)})
    for emitter in call("GetSystemSummary", {"system": ref(path)})["emitters"]:
        call("RemoveEmitter", {"emitterRef": stack(path, emitter["emitterName"])})
    return path


def emitter(system, name, rate, life, size, speed, cone, lift, drag, rgb, alpha, material, radius=10.0, aligned=False, curl=0.0,
            foot=False, sorted_=False):
    """One sprite emitter. life, size and speed are (min, max); size may be ((w, h)) for a tall sprite.
    rgb and alpha are HLSL over the particle's age (0 at birth, 1 at death). foot: the sprite stands on the
    particle's place (a flame rises from it) instead of being centred on it. sorted_: far sprites are drawn
    first, which sprites that lie over the picture need and sprites that add light do not."""
    call("AddEmitter", {"system": ref(system), "templateEmitter": ref(FOUNTAIN), "emitterName": name})
    put = lambda script, module, key, data: set_input(system, name, script, module, key, data)  # noqa: E731
    put("EmitterUpdateScript", "SpawnRate", "SpawnRate", f(rate))
    put("ParticleSpawnScript", "InitializeParticle", "Lifetime Min", f(life[0]))
    put("ParticleSpawnScript", "InitializeParticle", "Lifetime Max", f(life[1]))
    put("ParticleSpawnScript", "InitializeParticle", "Color", colour(1, 1, 1, 1))
    if isinstance(size[0], tuple):
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Size Mode", enum("/Niagara/Enums/ENiagara_SizeScaleMode.ENiagara_SizeScaleMode", "ENiagara_SizeScaleMode::NewEnumerator4"))
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Size", v2(*size[0]))
    else:
        put("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Min", f(size[0]))
        put("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Max", f(size[1]))
    if foot:
        # The template turns every sprite a random 0 to 360 degrees: right for a round dab, wrong for a flame,
        # which stands up and only leans a little.
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Rotation Angle Min", f(-7.0))
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Rotation Angle Max", f(7.0))
    put("ParticleSpawnScript", "ShapeLocation", "Sphere Radius", f(radius))
    call("SetStackInputData", {"stackInputRef": stack(system, name, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"]), "inputData": f(speed[0])})
    call("SetStackInputData", {"stackInputRef": stack(system, name, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"]), "inputData": f(speed[1])})
    put("ParticleSpawnScript", "AddVelocity", "Cone Angle", f(cone))
    put("ParticleUpdateScript", "GravityForce", "Gravity", v3(0, 0, lift))
    put("ParticleUpdateScript", "Drag", "Drag", f(drag))
    put("ParticleUpdateScript", "ScaleColor", "Scale RGB", hlsl(rgb))
    put("ParticleUpdateScript", "ScaleColor", "Scale Alpha", hlsl(alpha))
    if curl > 0.0:
        call("AddModule", {"moduleLocationRef": stack(system, name, "ParticleUpdateScript"),
                           "moduleAsset": ref("/Niagara/Modules/Update/Forces/CurlNoiseForce.CurlNoiseForce")})
        put("ParticleUpdateScript", "CurlNoiseForce", "Noise Strength", f(curl))
        # A force added by tool lands under the solver; the editor offers the fix (move it above), take it.
        # One fix at a time: applying a fix changes the list, so read the list again after each.
        for _ in range(6):
            fixable = [(issue, fix) for issue in call("GetStackIssues", {"system": ref(system)})["issues"]
                       if issue["severity"] == "Error" for fix in issue.get("fixes", []) if fix.get("style") == "Fix"]
            if not fixable:
                break
            issue, fix = fixable[0]
            try:
                call("ApplyStackIssueFix", {"system": ref(system), "issueId": issue["issueId"], "fixId": fix["fixId"]})
            except RuntimeError as error:
                # The tool applies the fix, recompiles, then cannot find the issue it just removed. The next
                # read of the list is the judge of whether anything is still wrong.
                if "No stack issue" not in str(error):
                    raise
    look = '{"Material":{"refPath":"%s"},"Alignment":"%s","bCastShadows":false,"PivotInUVSpace":{"x":0.5,"y":%s},"SortMode":"%s"}' % (
        material, "VelocityAligned" if aligned else "Unaligned", "1.0" if foot else "0.5", "ViewDepth" if sorted_ else "None")
    call("SetRendererData", {"rendererRef": stack(system, name, renderer=0), "rendererData": {"propertyValues": look}})


def fire():
    """A fire the size of a doorway: tongues of flame, embers that wander up, a little dark smoke above.
    Brightness is in the picture's own terms: the film is exposed for a mid grey of 5, a lit window glows at 22,
    so flame sits at 15 to 45. The first try used 2 to 4 and could not be seen at all against a lit wall."""
    system = new_system("NS_Fire")
    # Smoke: lit orange from below where it leaves the flames, dark by the time it is overhead.
    emitter(system, "Smoke", rate=9, life=(2.6, 4.4), size=(150, 240), speed=(80, 140), cone=12, lift=30, drag=0.2,
            rgb="lerp(float3(1.6, 0.6, 0.18), float3(0.10, 0.085, 0.08), saturate(%s * 2.5))" % AGE,
            # It shows only once it has climbed out of the flames: smoke inside them turned the gold grey-green.
            alpha="0.55 * saturate((%s - 0.22) * 3.0) * saturate((1.0 - %s) * 1.6)" % (AGE, AGE),
            material=SMOKE, radius=40, sorted_=True)
    # The glow at the foot: a few big soft dabs, so the flames have a bright bed to rise from.
    emitter(system, "Glow", rate=10, life=(0.35, 0.6), size=(110, 160), speed=(10, 40), cone=30, lift=0, drag=1.0,
            rgb="float3(20.0, 9.0, 2.2)",
            alpha="0.5 * saturate(%s * 6.0) * saturate(1.0 - %s)" % (AGE, AGE),
            material=ADD, radius=20)
    # The flames: tall upright tongues standing on their foot. They hardly travel; the rising is the noise that
    # climbs through them. Their colour is the material's (deep red, orange, gold); the particle gives the
    # strength, and its alpha is the flame's life: as it falls the tongue is worn to wisps.
    emitter(system, "Flames", rate=15, life=(0.7, 1.3), size=((96, 240),), speed=(15, 45), cone=20, lift=30, drag=0.4,
            rgb="float3(20.0, 20.0, 20.0)",
            alpha="saturate(%s * 5.0) * saturate(1.15 - %s)" % (AGE, AGE),
            material=FLAME, radius=44, foot=True, sorted_=True)
    emitter(system, "Embers", rate=16, life=(1.6, 3.4), size=(2.5, 5.5), speed=(110, 300), cone=24, lift=46, drag=0.35,
            rgb="lerp(float3(60.0, 28.0, 6.0), float3(24.0, 4.0, 0.4), %s)" % AGE,
            alpha="saturate(%s * 10.0) * saturate((1.0 - %s) * 3.0)" % (AGE, AGE),
            material=ADD, radius=40, curl=90.0)
    return system


EFFECTS = {"fire": fire}

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--only")
    opts = parser.parse_args()
    print(noise_png())
    print(py(os.path.join(HERE, "make_fx_materials.py")))
    for key, build in EFFECTS.items():
        if not opts.only or opts.only == key:
            made = build()
            state = call("GetSystemCompileState", {"system": ref(made)})
            errors = [i for i in call("GetStackIssues", {"system": ref(made)})["issues"] if i["severity"] != "Info"]
            print(key, "->", made, state.get("aggregateStatus"), "errors:", [e["shortDescription"] + " @ " + e["stackDisplayPath"] for e in errors])
