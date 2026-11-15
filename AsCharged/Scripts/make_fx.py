"""Build the game's particle effects (Niagara) from nothing, through the editor's Niagara toolset.

    python AsCharged/Scripts/make_fx.py [--only fire]

Like the sets, the effects are built by script and can be rebuilt at any time. Each system starts from an
engine template, has its template emitters removed, and gets its own emitters (each begun from the engine's
"Fountain" emitter: spawn rate, a cone of velocity, gravity, drag, colour over life) with every value set here.
Written during the jam (2026-11-12), after the first fire (cones moved by code) was rightly thrown out.
"""
import argparse
import json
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
    """Steel on steel, or a bullet knocked off a blade. Along the system's forward (X, the way the blow is thrown
    off): a white-hot flash for a few hundredths of a second, a fan of long streaks that
    arc down as they cool from white through gold to red, a few heavier bits that glow longer and fall, and a
    breath of grey. The game sets how many and how fast (User.Count, User.Speed).
    Nov 12's version threw equal streaks round the whole sphere at once: frozen, it read as a drawn sun."""
    system = new_system("NS_Sparks")
    user(system, Count=16, Speed=460.0)
    # The fan: thrown off along the blow, not round it; speeds spread wide so the streaks differ in length
    # (the template draws a sprite longer the faster it flies).
    burst(system, "Streaks", count="User.Count * 2.5", life=(0.2, 0.65), size=((1.4, 12.0), (2.2, 26.0)),
          speed=("User.Speed * 0.7", "User.Speed * 2.6"), cone=55, gravity=-1200, drag=1.1,
          rgb="lerp(lerp(float3(90.0, 80.0, 60.0), float3(70.0, 36.0, 10.0), saturate(%s * 3.0)), float3(30.0, 6.0, 1.0), saturate(%s * 1.6 - 0.4))" % (AGE, AGE),
          alpha="saturate((1.0 - %s) * 2.5)" % AGE, material=ADD, stretch=True)
    # A second, smaller spray a moment later: steel keeps shedding after the hit, and a spark-burst that is all
    # one instant reads as a drawing.
    burst(system, "Late", count="max(User.Count / 2, 4)", life=(0.15, 0.45), size=((1.4, 5.0), (2.2, 9.0)),
          speed=("User.Speed * 0.3", "User.Speed * 1.1"), cone=80, gravity=-1400, drag=2.0,
          rgb="lerp(float3(70.0, 40.0, 12.0), float3(26.0, 5.0, 0.8), %s)" % AGE,
          alpha="saturate((1.0 - %s) * 2.5)" % AGE, material=ADD, stretch=True)
    put_late = lambda key, data: set_input(system, "Late", "EmitterUpdateScript", "SpawnBurst_Instantaneous", key, data)  # noqa: E731
    put_late("Spawn Time", f(0.035))
    # Heavier bits: fly less far, glow longer, fall: the eye reads them as metal, not as light.
    burst(system, "Bits", count="max(User.Count / 3, 4)", life=(0.5, 1.0), size=((2.2, 2.2), (3.6, 3.6)),
          speed=("User.Speed * 0.2", "User.Speed * 0.6"), cone=70, gravity=-980, drag=0.8,
          rgb="lerp(float3(60.0, 32.0, 10.0), float3(18.0, 3.0, 0.4), %s)" % AGE,
          alpha="saturate((1.0 - %s) * 2.0)" % AGE, material=ADD)
    # The flash: small and white at its heart, gone in a few hundredths of a second. (The light it throws on the
    # fighters is the game's own clash lamp, UACCombatSubsystem::ClashLight; a particle light as well doubled it.)
    burst(system, "Flash", count=1, life=(0.06, 0.07), size=((44, 44), (54, 54)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(60.0, 50.0, 36.0)", alpha="pow(saturate(1.0 - %s), 2.0)" % AGE, material=ADD)
    burst(system, "Glint", count=1, life=(0.09, 0.11), size=((150, 4), (190, 5)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(40.0, 34.0, 24.0)", alpha="pow(saturate(1.0 - %s), 1.5)" % AGE, material=ADD)
    burst(system, "Smoke", count=3, life=(0.5, 0.9), size=((14, 14), (26, 26)), speed=(20, 90), cone=60, gravity=20, drag=3.0,
          rgb="float3(1.3, 1.25, 1.2)", alpha="0.3 * saturate(%s * 10.0) * saturate(1.0 - %s)" % (AGE, AGE),
          material=SMOKE, sorted_=True)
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
    # Nov 13, 13:40: seen in the game at the house front, four tongues of up to 3.8 m from 76 cm read as one flat
    # painted wedge over the window. A crowd instead: smaller, more of them, from a wider bed.
    emitter(system, "Flames", rate=9.0, life=(1.6, 2.3), size=((110, 230),), speed=(4, 14), cone=10, lift=0, drag=1.0,
            rgb="float3(34.0, 34.0, 34.0)",
            alpha="saturate(%s * 6.0) * saturate((1.0 - %s) * 3.5)" % (AGE, AGE),
            material=BOOK, radius=60, foot=True, sorted_=True, book=(8, 8))
    emitter(system, "Embers", rate=16, life=(1.6, 3.4), size=(2.5, 5.5), speed=(110, 300), cone=24, lift=46, drag=0.35,
            rgb="lerp(float3(60.0, 28.0, 6.0), float3(24.0, 4.0, 0.4), %s)" % AGE,
            alpha="saturate(%s * 10.0) * saturate((1.0 - %s) * 3.0)" % (AGE, AGE),
            material=ADD, radius=40, curl=90.0)
    return system


DROP = "/Game/FX/M_FXDrop.M_FXDrop"


def blood():
    """A blow or a bullet that lands on a body: along the system's forward (X, the way the blow travels), a short
    spray of red drops that fall (the material is unlit: its red is stated in the picture's terms, mid grey 5;
    a "dark" 0.9 vanished in a night room), and a thin red mist that hangs for half a second. Kept small and brief (rated
    for teens: no pools, no stains, nothing that stays). The game sets how many (User.Count) and how hard (Speed)."""
    system = new_system("NS_Blood")
    user(system, Count=12, Speed=320.0)
    # Sized for the camera (three to four metres off), not for the real thing: true-sized drops were specks.
    burst(system, "Drops", count="User.Count * 1.5", life=(0.35, 0.7), size=((3.0, 7.0), (5.5, 14.0)),
          speed=("User.Speed * 0.5", "User.Speed * 1.5"), cone=30, gravity=-980, drag=1.0,
          rgb="float3(5.0, 0.22, 0.16)", alpha="saturate((1.0 - %s) * 3.0)" % AGE, material=DROP, stretch=True, sorted_=True)
    burst(system, "Beads", count="max(User.Count / 2, 3)", life=(0.4, 0.8), size=((2.6, 2.6), (4.5, 4.5)),
          speed=("User.Speed * 0.2", "User.Speed * 0.6"), cone=50, gravity=-980, drag=1.0,
          rgb="float3(4.0, 0.16, 0.12)", alpha="saturate((1.0 - %s) * 3.0)" % AGE, material=DROP, sorted_=True)
    burst(system, "Mist", count=5, life=(0.3, 0.55), size=((30, 30), (60, 60)), speed=("User.Speed * 0.15", "User.Speed * 0.45"),
          cone=35, gravity=-60, drag=4.0, rgb="float3(3.5, 0.18, 0.14)",
          alpha="0.6 * saturate(%s * 12.0) * saturate(1.0 - %s)" % (AGE, AGE), material=SMOKE, sorted_=True)
    return system


def water():
    """Water at the washstand (his second play, Nov 14: "a particle effect on the sink for water"): cupped hands and a
    poured jug throw pale drops that fall back into the bowl, and a breath of spray. In the picture's terms (mid grey 5):
    the drops are a cold pale blue-white, a little brighter than the room."""
    system = new_system("NS_Water")
    user(system, Count=14, Speed=180.0)
    burst(system, "Drops", count="User.Count * 1.5", life=(0.3, 0.6), size=((1.6, 4.0), (3.0, 8.0)),
          speed=("User.Speed * 0.4", "User.Speed * 1.3"), cone=60, gravity=-980, drag=1.2,
          rgb="float3(3.2, 3.6, 4.2)", alpha="0.8 * saturate((1.0 - %s) * 3.0)" % AGE, material=DROP, stretch=True, sorted_=True)
    burst(system, "Beads", count="max(User.Count / 2, 4)", life=(0.35, 0.7), size=((1.6, 1.6), (2.8, 2.8)),
          speed=("User.Speed * 0.2", "User.Speed * 0.7"), cone=80, gravity=-980, drag=1.0,
          rgb="float3(3.6, 4.0, 4.6)", alpha="0.8 * saturate((1.0 - %s) * 3.0)" % AGE, material=DROP, sorted_=True)
    burst(system, "Spray", count=4, life=(0.25, 0.5), size=((14, 14), (26, 26)), speed=("User.Speed * 0.1", "User.Speed * 0.3"),
          cone=50, gravity=-40, drag=4.0, rgb="float3(2.4, 2.6, 2.9)",
          alpha="0.35 * saturate(%s * 12.0) * saturate(1.0 - %s)" % (AGE, AGE), material=SMOKE, sorted_=True)
    return system


def steam():
    """Steam off the pot on the kitchen's stove (his note, Nov 14 evening: "no steam on top"): a few soft pale puffs that
    rise slowly, widen and thin out. The game sends one every half second while the kitchen plays."""
    system = new_system("NS_Steam")
    user(system, Count=3, Speed=30.0)
    burst(system, "Puffs", count="User.Count", life=(1.6, 2.6), size=((10, 10), (26, 26)), speed=("User.Speed * 0.6", "User.Speed * 1.4"),
          cone=18, gravity=35, drag=1.5, rgb="float3(16.0, 16.0, 16.5)",   # 2.2 was not seen at the film's exposure (frames, Nov 14 evening)
          alpha="0.45 * saturate(%s * 6.0) * saturate(1.0 - %s)" % (AGE, AGE), material=SMOKE, sorted_=True)
    return system


COLLISION = "/Niagara/Modules/Collision/Collision.Collision"
LIGHTS = "/Script/Niagara.NiagaraLightRendererProperties"
BENT = "/Game/FX/M_FXBentAir.M_FXBentAir"


def fix_order(system):
    """A module added by tool lands under the solver; take the editor's own fixes (move it above), one at a time."""
    for _ in range(8):
        fixable = [(issue, fix) for issue in call("GetStackIssues", {"system": ref(system)})["issues"]
                   if issue["severity"] == "Error" for fix in issue.get("fixes", []) if fix.get("style") == "Fix"]
        if not fixable:
            return
        issue, fix = fixable[0]
        try:
            call("ApplyStackIssueFix", {"system": ref(system), "issueId": issue["issueId"], "fixId": fix["fixId"]})
        except RuntimeError as error:
            if "No stack issue" not in str(error):
                raise


def collide(system, name, restitution, friction):
    """The engine's collision module on a burst: the particles meet the floor and walls (traced against the world, as
    the emitters run on the CPU), bounce by restitution and slide by friction."""
    call("AddModule", {"moduleLocationRef": stack(system, name, "ParticleUpdateScript"), "moduleAsset": ref(COLLISION)})
    set_input(system, name, "ParticleUpdateScript", "Collision", "Restitution", f(restitution))
    set_input(system, name, "ParticleUpdateScript", "Collision", "Friction", f(friction))
    fix_order(system)


def bullet_cut():
    """L1 (his word, Nov 15: the bullet cut is the best moment in the game). Where the knife meets the bullet, along the
    system's forward (X: back down the bullet's line): a ring of bent air that opens and is gone in a fifth of a second;
    the white-hot fan as NS_Sparks throws it, whose streaks now strike the floor and skitter along it; a few heavier
    sparks thrown low that bounce and slide; and three or four embers that each carry a small light, so the floor and
    his face are lit by them as they die. In the picture's terms (mid grey 5). The game sets Count and Speed."""
    system = new_system("NS_BulletCut")
    user(system, Count=16, Speed=520.0)
    burst(system, "Streaks", count="User.Count * 2.5", life=(0.3, 0.8), size=((1.4, 12.0), (2.2, 26.0)),
          speed=("User.Speed * 0.7", "User.Speed * 2.6"), cone=55, gravity=-1200, drag=1.1,
          rgb="lerp(lerp(float3(90.0, 80.0, 60.0), float3(70.0, 36.0, 10.0), saturate(%s * 3.0)), float3(30.0, 6.0, 1.0), saturate(%s * 1.6 - 0.4))" % (AGE, AGE),
          alpha="saturate((1.0 - %s) * 2.5)" % AGE, material=ADD, stretch=True)
    collide(system, "Streaks", restitution=0.35, friction=0.2)
    burst(system, "Skitter", count="max(User.Count / 2, 6)", life=(0.8, 1.4), size=((1.6, 5.0), (2.4, 10.0)),
          speed=("User.Speed * 0.5", "User.Speed * 1.3"), cone=75, gravity=-1500, drag=0.5,
          rgb="lerp(float3(80.0, 52.0, 18.0), float3(24.0, 4.0, 0.6), saturate(%s * 1.3))" % AGE,
          alpha="saturate((1.0 - %s) * 2.0)" % AGE, material=ADD, stretch=True)
    collide(system, "Skitter", restitution=0.3, friction=0.12)
    burst(system, "Embers", count=4, life=(0.9, 1.3), size=((3.2, 3.2), (4.6, 4.6)),
          speed=("User.Speed * 0.15", "User.Speed * 0.45"), cone=75, gravity=-980, drag=0.8,
          rgb="lerp(float3(60.0, 30.0, 8.0), float3(14.0, 2.4, 0.3), %s)" % AGE,
          alpha="saturate((1.0 - %s) * 1.6)" % AGE, material=ADD)
    collide(system, "Embers", restitution=0.25, friction=0.4)
    # NOT DONE (Nov 15, 02:00): the embers' own light. The engine's light renderer on this emitter (radius 100, the
    # ember's colour, up to 30 times brighter) lit nothing in the game's view in three tests; time-boxed out. The cut's
    # lamp (UACCombatSubsystem::ClashLight) still lights him at the cut. Next: find why, or pooled point lights.
    burst(system, "Flash", count=1, life=(0.06, 0.07), size=((44, 44), (54, 54)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(60.0, 50.0, 36.0)", alpha="pow(saturate(1.0 - %s), 2.0)" % AGE, material=ADD)
    burst(system, "Glint", count=1, life=(0.09, 0.11), size=((150, 4), (190, 5)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(40.0, 34.0, 24.0)", alpha="pow(saturate(1.0 - %s), 1.5)" % AGE, material=ADD)
    # The ring: one sprite facing the lens; the material opens the ring as the particle ages (its alpha is the life left).
    burst(system, "BentAir", count=1, life=(0.2, 0.22), size=((80, 80), (80, 80)), speed=(0, 0), cone=1, gravity=0, drag=0,
          rgb="float3(1.0, 1.0, 1.0)", alpha="saturate(1.0 - %s)" % AGE, material=BENT, sorted_=True)
    return system


RIBBONS = "/Script/Niagara.NiagaraRibbonRendererProperties"
DUST = "/Game/FX/M_FXDust.M_FXDust"


def dust_motes():
    """L2 (his word, Nov 15): air you can see. Slow dust drifting in a room near its window, a mote at a time, each
    for most of ten seconds; lit only by the room's lights, so it is seen where the moon's shaft passes through it."""
    system = new_system("NS_Dust")
    emitter(system, "Motes", rate=9, life=(7.0, 11.0), size=(0.7, 1.4), speed=(1.0, 4.0), cone=180.0, lift=-1.5, drag=0.6,
            rgb="float3(1.0, 1.0, 1.0)", alpha="0.55 * sin(%s * 3.14159)" % AGE, material=DUST, radius=110.0, curl=6.0, sorted_=True)
    return system




def rain():
    """The street's drizzle (his play, Nov 15: "the weather, the wind, little particle effects"): fine streaks falling
    round him for the walk home, seen where the lamps light them (the house's panes already run with rain, L3), the
    wind turning them a little. The game hangs it over him in the street and takes it away at his door."""
    system = new_system("NS_Rain")
    emitter(system, "Drops", rate=1300, life=(0.55, 0.8), size=((0.9, 30.0),), speed=(0.0, 0.0), cone=0.0, lift=-2600.0,
            drag=0.0, rgb="float3(2.6, 2.7, 3.0)", alpha="0.45 * saturate(%s * 8.0) * saturate((1.0 - %s) * 6.0)" % (AGE, AGE),
            material=DUST, radius=1100.0, aligned=True, curl=30.0)
    return system


def blade_trail():
    """L4 (his word, Nov 15): a trail on the knife, only on a committed blow, so it is also the tell (note 26). Attached
    at the blade's tip by the game and switched on as a blow commits: a thin ribbon of cold light along the path the
    tip has just drawn, a seventh of a second long, brightest at the tip and gone at its tail. Steady, no flicker."""
    system = new_system("NS_BladeTrail")
    emitter(system, "Trail", rate=240, life=(0.14, 0.14), size=(1.0, 1.0), speed=(0.0, 0.0), cone=0.0, lift=0.0, drag=0.0,
            rgb="float3(7.0, 7.4, 8.4)", alpha="pow(saturate(1.0 - %s), 1.6)" % AGE, material=BEAM, radius=0.0)
    put = lambda key, data: set_input(system, "Trail", "ParticleSpawnScript", "InitializeParticle", key, data)  # noqa: E731
    put("Ribbon Width Mode", {"struct": ref("/Script/NiagaraEditor.NiagaraExt_StackInputData_Enum"), "value": {
        "enum": ref("/Niagara/Enums/Ribbons/ENiagara_UnsetDirectSet.ENiagara_UnsetDirectSet"), "enumName": "ENiagara_UnsetDirectSet::NewEnumerator1"}})
    put("Ribbon Width", f(3.5))
    # the sub-frame spawns are laid along the tip's path, not stacked where it was at the frame's start
    call("SetEmitterData", {"emitterRef": stack(system, "Trail"), "emitterData": {"propertyValues": json.dumps({"bInterpolatedSpawning": True})}})
    call("RemoveRenderer", {"rendererRef": stack(system, "Trail", renderer=0)})
    made = call("AddRenderer", {"newRendererLocation": stack(system, "Trail"), "rendererClass": ref(RIBBONS)})
    index = made.get("index", made.get("rendererIndex", 0)) if isinstance(made, dict) else 0
    call("SetRendererData", {"rendererRef": stack(system, "Trail", renderer=index), "rendererData": {"propertyValues": json.dumps(
        {"material": {"refPath": BEAM}, "bCastShadows": False})}})
    return system


EFFECTS = {"fire": fire, "sparks": sparks, "shot": shot, "blood": blood, "water": water, "steam": steam,
           "bulletcut": bullet_cut, "bladetrail": blade_trail, "dust": dust_motes, "rain": rain}   # shot borrows a setting from sparks: keep the order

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
