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
BOOK = "/Game/FX/M_FXFlameBook.M_FXFlameBook"
SUBUV = "/Niagara/Modules/Update/SubUV/SubUVAnimation.SubUVAnimation"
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
            foot=False, sorted_=False, book=None):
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
        if book:
            # Each flame its own height (0.75 to 1.25 of the given size): equal sprites made a flat-topped comb.
            put("ParticleSpawnScript", "InitializeParticle", "Sprite Size", hlsl(
                "float2(%g, %g) * (0.75 + 0.5 * frac(sin(Engine.Time * 917.31 + Emitter.Age * 37.7) * 43758.5453))" % size[0]))
        else:
            put("ParticleSpawnScript", "InitializeParticle", "Sprite Size", v2(*size[0]))
    else:
        put("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Min", f(size[0]))
        put("ParticleSpawnScript", "InitializeParticle", "Uniform Sprite Size Max", f(size[1]))
    if foot:
        # The template turns every sprite a random 0 to 360 degrees: right for a round dab, wrong for a flame,
        # which stands up and only leans a little.
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Rotation Angle Min", f(-10.0))
        put("ParticleSpawnScript", "InitializeParticle", "Sprite Rotation Angle Max", f(10.0))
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
    if book:
        # The engine's SubUV Animation module: each particle plays the flipbook's frames once over its life.
        call("AddModule", {"moduleLocationRef": stack(system, name, "ParticleUpdateScript"), "moduleAsset": ref(SUBUV)})
        # The plain (first) version of the module: frame = lookup x frames. The newer one reads the frame count
        # from a renderer it must be pointed at, and left alone it played one frame for ever (seen Nov 13).
        # Each particle starts somewhere else in the flipbook (its own random, written at birth): started
        # together, the tongues rose in step like a comb.
        put("ParticleUpdateScript", "SubUVAnimation", "Number Of Frames", f(book[0] * book[1]))
        put("ParticleUpdateScript", "SubUVAnimation", "SubUV Lookup Index",
            hlsl("frac(Particles.MaterialRandom + %s * 0.9) * 0.999" % AGE))
    look = '{"Material":{"refPath":"%s"},"Alignment":"%s","bCastShadows":false,"PivotInUVSpace":{"x":0.5,"y":%s},"SortMode":"%s"%s}' % (
        material, "VelocityAligned" if aligned else "Unaligned", "1.0" if foot else "0.5", "ViewDepth" if sorted_ else "None",
        ',"SubImageSize":{"x":%d,"y":%d},"bSubImageBlend":true' % book if book else "")
    call("SetRendererData", {"rendererRef": stack(system, name, renderer=0), "rendererData": {"propertyValues": look}})


BURST = "/Niagara/DefaultAssets/Templates/Emitters/DirectionalBurst.DirectionalBurst"
BEAM_EMITTER = "/Niagara/DefaultAssets/Templates/Emitters/StaticBeam.StaticBeam"
BEAM = "/Game/FX/M_FXBeam.M_FXBeam"
INT = "/Script/Niagara.NiagaraInt32"
FLOAT = "/Script/Niagara.NiagaraFloat"


def number(x):
    """A number as it is, or an expression (a string) that may name what the game passes in: 'User.Speed * 0.35'."""
    return hlsl(x) if isinstance(x, str) else f(x)


def whole(x):
    return hlsl(x) if isinstance(x, str) else {"struct": ref(INT), "value": {"value": int(x)}}


def user(system, **defaults):
    """What the game may set on each use of a system (read in expressions as User.<Name>). A whole number
    stays whole; anything else is a float."""
    call("AddUserVariables", {"system": ref(system), "variablesToAdd": [
        {"name": name, "type": {"classStructOrEnum": ref(INT if isinstance(default, int) else FLOAT)},
         "defaultValue": {"struct": ref(INT if isinstance(default, int) else FLOAT), "value": {"value": default}}}
        for name, default in defaults.items()]})


def burst(system, name, count, life, size, speed, cone, gravity, drag, rgb, alpha, material, stretch=False, sorted_=False):
    """One emitter that throws all its sprites at once, in a cone along the system's forward (X), and is done.
    Begun from the engine's "Directional Burst" (spawn burst, cone velocity, gravity, drag, sprites drawn longer
    the faster they fly). life is (min, max); size is ((w, h) min, (w, h) max); speed is (min, max) and, like
    count, may be an expression. stretch: streaks along their flight (sparks); else plain sprites facing the lens."""
    call("AddEmitter", {"system": ref(system), "templateEmitter": ref(BURST), "emitterName": name})
    put = lambda script, module, key, data: set_input(system, name, script, module, key, data)  # noqa: E731
    put("EmitterUpdateScript", "SpawnBurst_Instantaneous", "Spawn Count", whole(count))
    put("ParticleSpawnScript", "InitializeParticle", "Lifetime Min", f(life[0]))
    put("ParticleSpawnScript", "InitializeParticle", "Lifetime Max", f(life[1]))
    put("ParticleSpawnScript", "InitializeParticle", "Color", colour(1, 1, 1, 1))
    put("ParticleSpawnScript", "InitializeParticle", "Sprite Size Min", v2(*size[0]))
    put("ParticleSpawnScript", "InitializeParticle", "Sprite Size Max", v2(*size[1]))
    call("SetStackInputData", {"stackInputRef": stack(system, name, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Minimum"]), "inputData": number(speed[0])})
    call("SetStackInputData", {"stackInputRef": stack(system, name, "ParticleSpawnScript", "AddVelocity", ["Velocity Speed", "Maximum"]), "inputData": number(speed[1])})
    put("ParticleSpawnScript", "AddVelocity", "Cone Angle", f(cone))
    put("ParticleUpdateScript", "GravityForce", "Gravity", v3(0, 0, gravity))
    put("ParticleUpdateScript", "Drag", "Drag", f(drag))
    put("ParticleUpdateScript", "ScaleColor", "Scale RGB", hlsl(rgb))
    put("ParticleUpdateScript", "ScaleColor", "Scale Alpha", hlsl(alpha))
    if not stretch:
        call("SetModuleEnabled", {"moduleRef": stack(system, name, "ParticleUpdateScript", "ScaleSpriteSizeBySpeed"), "bEnabled": False})
    look = '{"Material":{"refPath":"%s"},"Alignment":"%s","bCastShadows":false,"SortMode":"%s"}' % (
        material, "VelocityAligned" if stretch else "Unaligned", "ViewDepth" if sorted_ else "None")
    call("SetRendererData", {"rendererRef": stack(system, name, renderer=0), "rendererData": {"propertyValues": look}})


def sparks():
    """Steel on steel, or a bullet off a blade: a spray of hot streaks along the system's forward that fall and
    die in a third of a second, and one soft flash where the blow landed. The game sets how many and how fast."""
    system = new_system("NS_Sparks")
    user(system, Count=16, Speed=460.0)
    # Sizes were first set as the real thing is (a millimetre of hot steel): at the duel's distance that was a
    # few grey pixels. These are drawn as a film draws sparks: long, bright, more of them than the blow made.
    burst(system, "Streaks", count="User.Count * 2", life=(0.2, 0.55), size=((1.4, 9.0), (2.4, 20.0)),
          speed=("User.Speed * 0.4", "User.Speed * 1.3"), cone=140, gravity=-980, drag=2.2,
          rgb="lerp(float3(64.0, 38.0, 14.0), float3(30.0, 7.0, 1.0), saturate(%s * 1.3))" % AGE,
          alpha="saturate((1.0 - %s) * 3.0)" % AGE, material=ADD, stretch=True)
    # A few heavier bits that fly less far and glow longer: the eye reads them as metal, not as light.
    burst(system, "Bits", count="max(User.Count / 4, 3)", life=(0.4, 0.9), size=((1.8, 1.8), (3.0, 3.0)),
          speed=("User.Speed * 0.15", "User.Speed * 0.5"), cone=160, gravity=-980, drag=1.0,
          rgb="lerp(float3(50.0, 28.0, 10.0), float3(20.0, 4.0, 0.5), %s)" % AGE,
          alpha="saturate((1.0 - %s) * 2.0)" % AGE, material=ADD)
    burst(system, "Flash", count=1, life=(0.08, 0.10), size=((62, 62), (80, 80)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(30.0, 22.0, 12.0)", alpha="pow(saturate(1.0 - %s), 2.0)" % AGE, material=ADD)
    return system


def shot():
    """A pistol shot, placed at the muzzle and turned along the bullet's way: the bullet's line for a tenth of a
    second, a flash, a short tongue of burning powder, and a breath of smoke that hangs. The game sets the
    length of the line (how far the bullet went)."""
    system = new_system("NS_Shot")
    user(system, Length=600.0)
    call("AddEmitter", {"system": ref(system), "templateEmitter": ref(BEAM_EMITTER), "emitterName": "Line"})
    put = lambda script, module, key, data: set_input(system, "Line", script, module, key, data)  # noqa: E731
    # The engine's beam plays for ever; this one is drawn once. "Once" is borrowed from the burst template.
    once = call("GetStackInputData", {"stackInputRef": stack("/Game/FX/NS_Sparks.NS_Sparks", "Streaks", "EmitterUpdateScript", "EmitterState", ["Loop Behavior"])})
    put("EmitterUpdateScript", "EmitterState", "Loop Behavior", once.get("inputData", once))
    put("EmitterUpdateScript", "EmitterState", "Loop Duration", f(0.3))
    put("EmitterUpdateScript", "BeamEmitterSetup", "Absolute Beam Start", {"struct": ref("/Script/Niagara.NiagaraBool"), "value": {"value": 0}})
    put("EmitterUpdateScript", "BeamEmitterSetup", "Beam Start", v3(0, 0, 0))
    put("EmitterUpdateScript", "BeamEmitterSetup", "Beam End", hlsl("float3(User.Length, 0.0, 0.0)"))
    put("EmitterUpdateScript", "SpawnBurst_Instantaneous", "Spawn Count", whole(12))
    put("ParticleSpawnScript", "InitializeParticle", "Lifetime", f(0.14))
    put("ParticleSpawnScript", "BeamWidth", "Beam Width", f(5.5))
    put("ParticleUpdateScript", "Color", "Color", colour(34.0, 27.0, 17.0, 1.0))
    put("ParticleUpdateScript", "Color", "Scale Alpha", hlsl("pow(saturate(1.0 - %s), 1.5)" % AGE))
    call("SetRendererData", {"rendererRef": stack(system, "Line", renderer=0),
                             "rendererData": {"propertyValues": '{"Material":{"refPath":"%s"},"bCastShadows":false}' % BEAM}})
    burst(system, "Flash", count=1, life=(0.06, 0.08), size=((70, 70), (92, 92)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(44.0, 32.0, 16.0)", alpha="pow(saturate(1.0 - %s), 2.0)" % AGE, material=ADD)
    burst(system, "Tongue", count=14, life=(0.05, 0.12), size=((1.6, 10.0), (2.8, 22.0)), speed=(500, 1700), cone=34, gravity=0, drag=6.0,
          rgb="lerp(float3(60.0, 40.0, 18.0), float3(30.0, 8.0, 1.0), %s)" % AGE,
          alpha="saturate((1.0 - %s) * 2.0)" % AGE, material=ADD, stretch=True)
    burst(system, "Smoke", count=5, life=(0.7, 1.5), size=((22, 22), (46, 46)), speed=(30, 160), cone=50, gravity=28, drag=2.5,
          rgb="float3(1.1, 1.0, 0.95)", alpha="0.45 * saturate(%s * 8.0) * saturate(1.0 - %s)" % (AGE, AGE),
          material=SMOKE, sorted_=True)
    return system


def fire():
    """A fire the size of a doorway: tongues of flame, embers that wander up, a little dark smoke above.
    Brightness is in the picture's own terms: the film is exposed for a mid grey of 5, a lit window glows at 22,
    so flame sits at 15 to 45. The first try used 2 to 4 and could not be seen at all against a lit wall."""
    system = new_system("NS_Fire")
    # Smoke: lit orange from below where it leaves the flames, dark by the time it is overhead.
    emitter(system, "Smoke", rate=7, life=(3.0, 4.6), size=(170, 280), speed=(110, 170), cone=12, lift=30, drag=0.2,
            rgb="lerp(float3(2.4, 0.9, 0.3), float3(0.22, 0.19, 0.17), saturate((%s - 0.3) * 2.5))" % AGE,
            # It shows only once it has climbed well out of the flames (a dark blob sitting on them read as a hat),
            # and stays thin: a veil the wall shows through.
            alpha="0.32 * saturate((%s - 0.38) * 3.0) * saturate((1.0 - %s) * 1.6)" % (AGE, AGE),
            material=SMOKE, radius=40, sorted_=True)
    # The glow at the foot: a few big soft dabs, so the flames have a bright bed to rise from.
    emitter(system, "Glow", rate=14, life=(0.35, 0.6), size=(140, 200), speed=(10, 40), cone=30, lift=0, drag=1.0,
            rgb="float3(34.0, 15.0, 3.5)",
            alpha="0.5 * saturate(%s * 6.0) * saturate(1.0 - %s)" % (AGE, AGE),
            material=ADD, radius=20)
    # The flames: a simulated flame played as a flipbook (fx_sim.py; 64 frames, about two seconds of fire) on a few
    # tall sprites that stand on their foot. Each plays it once over its life and fades in and out, and several
    # overlap at different points of it, so no loop is ever seen. (Until Nov 13 the tongues were a teardrop worn by
    # noise in the material: it read as a flat cut-out sheet.)
    emitter(system, "Flames", rate=4.0, life=(1.8, 2.5), size=((190, 380),), speed=(4, 14), cone=10, lift=0, drag=1.0,
            rgb="float3(34.0, 34.0, 34.0)",
            alpha="saturate(%s * 6.0) * saturate((1.0 - %s) * 3.5)" % (AGE, AGE),
            material=BOOK, radius=38, foot=True, sorted_=True, book=(8, 8))
    emitter(system, "Embers", rate=16, life=(1.6, 3.4), size=(2.5, 5.5), speed=(110, 300), cone=24, lift=46, drag=0.35,
            rgb="lerp(float3(60.0, 28.0, 6.0), float3(24.0, 4.0, 0.4), %s)" % AGE,
            alpha="saturate(%s * 10.0) * saturate((1.0 - %s) * 3.0)" % (AGE, AGE),
            material=ADD, radius=40, curl=90.0)
    return system


EFFECTS = {"fire": fire, "sparks": sparks, "shot": shot}   # shot borrows a setting from sparks: keep the order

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
