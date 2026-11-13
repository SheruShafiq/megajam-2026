"""Photograph a clip on a body in the open editor, without the game: a mesh actor away from the sets plays the clip at
given times (single-node animation), lit by its own lamp, seen from the front and the side. Shows what a clip itself does,
apart from the game's blending, layers and director.

  python AsCharged/Scripts/clip_stills.py --mesh /Game/.../SK_JudgeV2 --clip /Game/Anim/Judge/A_Preside
      --times 0,1,2,3 --out D:/t/x [--height 100]

Writes <out>/<clip>_<time>_<front|side>.png and a sheet <out>/<clip>_sheet.png. Written during the jam (2026-11-13).
"""
import argparse
import json
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

AT = (0.0, 70000.0, 0.0)
STAGE = r'''
import unreal
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("ClipStill_", "HeadProbe_")):
        eas.destroy_actor(a)
P = unreal.Vector(*ARGS["at"])
a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, P, unreal.Rotator(0, 0, 0))
a.set_actor_label("ClipStill_Body")
a.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.load_asset(ARGS["mesh"]))
for i, off in enumerate(((0, -300, 220), (300, -100, 200), (-200, 200, 250))):
    l = eas.spawn_actor_from_class(unreal.PointLight, P + unreal.Vector(*off))
    l.set_actor_label("ClipStill_Lamp%d" % i)
    l.point_light_component.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    l.point_light_component.set_intensity(150.0 if i == 0 else 60.0)
    l.point_light_component.set_editor_property("attenuation_radius", 2000.0)
floor = eas.spawn_actor_from_class(unreal.StaticMeshActor, P + unreal.Vector(0, 0, -5))
floor.set_actor_label("ClipStill_Floor")
floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
floor.set_actor_scale3d(unreal.Vector(6, 6, 0.1))
a.get_path_name()
'''


def look(cam, tgt):
    d = [t - c for t, c in zip(tgt, cam)]
    return {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mesh", required=True)
    ap.add_argument("--clip", required=True)
    ap.add_argument("--times", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--height", type=float, default=100)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    c = uemcp.Client(timeout=300)
    tmp = os.path.join(os.environ.get("TEMP", HERE), "clip_stills_%d.py" % os.getpid())
    open(tmp, "w", encoding="utf-8").write(STAGE)
    try:
        actor = c.python(tmp, {"mesh": a.mesh, "at": AT})
    finally:
        os.remove(tmp)
    world = next(w["world"] for w in c.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "Editor")
    name = a.clip.rsplit("/", 1)[1]
    files = []
    # the body faces +Y (modelled so); front camera on +Y, side on +X
    views = {"front": (0, 330, a.height + 20), "side": (330, 0, a.height + 20)}
    for t in [float(x) for x in a.times.split(",")]:
        c.tool("EditorToolset.ObjectToolset.SetProperties", {
            "instance": {"refPath": actor + ".SkeletalMeshComponent0"},
            "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                "AnimToPlay": a.clip + "." + name, "bSavedLooping": False, "bSavedPlaying": False, "SavedPosition": t, "SavedPlayRate": 1.0}})})
        for v, (dx, dy, dz) in views.items():
            cam = [AT[0] + dx, AT[1] + dy, AT[2] + dz]
            tgt = [AT[0], AT[1], AT[2] + a.height]
            f = os.path.join(a.out, "%s_%05.2f_%s.png" % (name, t, v))
            c.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {"world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]},
                   "rotation": look(cam, tgt), "projectionMode": "Perspective", "fOV": 40.0}, "mode": "Lit",
                   "options": {"width": 360, "height": 480, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=f)
            files.append(f)
    sheet = os.path.join(a.out, name + "_sheet.png")
    fronts = [f for f in files if f.endswith("_front.png")]
    sides = [f for f in files if f.endswith("_side.png")]
    subprocess.run(["magick", "(", *fronts, "+append", ")", "(", *sides, "+append", ")", "-append", sheet], check=True)
    print("sheet", sheet)


if __name__ == "__main__":
    main()
