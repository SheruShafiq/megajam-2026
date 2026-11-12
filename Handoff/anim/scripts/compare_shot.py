"""Side-by-side of attack clips as the player sees them: over the accused's shoulder, the wife facing him.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/anim/scripts/compare_shot.py --clips "/Game/Anim/Wife/A_Heavy@1.03,1.23" "/Game/Anim/Wife/A_Lib_SwordSlash@0.33,0.72" --out sheet.png

Each clip is one row. Times shown per row: the start, halfway up, t_raised, two frames of the swing between
t_raised and t_land, t_land, and the settle after it (the @raised,land numbers come from ue_handtrack.py).
Camera (the lead's game camera): 3.4 m behind the accused, 1 m to his right, 35 cm above his shoulder,
looking past him at her chest; 70 degree lens. Lit by the probe level's sun and sky. Written 2026-11-12.
"""
import argparse
import json
import math
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

STAGE = r'''
import unreal
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in eas.get_all_level_actors():
    if a.get_actor_label().startswith(("AnimStage_", "Duel_")):
        eas.destroy_actor(a)
def spawn(cls, label, loc, yaw=0.0):
    a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_label("Duel_" + label)
    return a
floor = spawn(unreal.StaticMeshActor, "Floor", (0, 100, -5))
floor.static_mesh_component.set_static_mesh(unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube"))
floor.set_actor_scale3d(unreal.Vector(10, 14, 0.1))
if not [x for x in eas.get_all_level_actors() if isinstance(x, unreal.DirectionalLight)]:
    spawn(unreal.DirectionalLight, "Sun", (0, 0, 500))
# The wife at the origin facing +Y (toward him); the accused 2.3 m away facing her.
wife = spawn(unreal.SkeletalMeshActor, "Wife", (0, 0, 0), 0.0)
wife.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.EditorAssetLibrary.load_asset(ARGS.get("mesh", "/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife")))
him = spawn(unreal.SkeletalMeshActor, "Accused", (0, 230, 0), 180.0)
him.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.EditorAssetLibrary.load_asset("/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused"))
him.skeletal_mesh_component.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
him.skeletal_mesh_component.override_animation_data(unreal.EditorAssetLibrary.load_asset("/Game/Anim/Accused/A_Idle"), False, False, 0.5, 0.0)
# Her sword in the right hand, at the game's own grip (ACPoses.h: ACGripRight).
sword = spawn(unreal.StaticMeshActor, "Sword", (0, 0, 0))
sword.static_mesh_component.set_static_mesh(unreal.EditorAssetLibrary.load_asset("/Game/Props/Sword/StaticMeshes/SM_Sword"))
sword.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
sword.attach_to_component(wife.skeletal_mesh_component, "hand_r", unreal.AttachmentRule.SNAP_TO_TARGET,
                          unreal.AttachmentRule.SNAP_TO_TARGET, unreal.AttachmentRule.KEEP_WORLD, False)
sword.root_component.set_editor_property("relative_location", unreal.Vector(0.922, -3.153, 7.380))
sword.root_component.set_editor_property("relative_rotation", unreal.Quat(0.011961, 0.050466, 0.027595, 0.998273).rotator())
{"wife": wife.get_path_name(), "him": him.get_path_name()}
'''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--clips", nargs="+", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--body", default="Wife", help="who attacks (stands where she stands)")
    a = ap.parse_args()
    client = uemcp.Client(timeout=300)

    def call(fn, *args, **kw):
        for _ in range(60):
            try:
                return fn(*args, **kw)
            except RuntimeError as e:
                if "slow task" not in str(e):
                    raise
                time.sleep(10)
        raise RuntimeError("editor stayed busy")

    stage = os.path.join(os.environ.get("TEMP", "."), "duel_stage.py")
    with open(stage, "w", encoding="utf-8") as fh:
        fh.write(STAGE)
    actors = call(client.python, stage, {"mesh": "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (a.body, a.body.lower(), a.body)})
    wife = actors["wife"]
    call(client.tool, "EditorToolset.ObjectToolset.SetProperties", {
        "instance": {"refPath": actors["him"] + ".SkeletalMeshComponent0"},
        "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
            "AnimToPlay": "/Game/Anim/Accused/A_Idle.A_Idle", "bSavedLooping": False, "bSavedPlaying": False,
            "SavedPosition": 0.5, "SavedPlayRate": 1.0}})})
    world = next(w["world"] for w in call(client.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
                 if w["worldType"] == "Editor")
    eye = (100.0, 230.0 + 340.0, 150.0 + 35.0)
    look = (0.0, 0.0, 120.0)
    d = [look[i] - eye[i] for i in range(3)]
    yaw = math.degrees(math.atan2(d[1], d[0]))
    pitch = math.degrees(math.atan2(d[2], math.hypot(d[0], d[1])))
    cam = {"location": {"x": eye[0], "y": eye[1], "z": eye[2]}, "rotation": {"pitch": pitch, "yaw": yaw, "roll": 0.0},
           "projectionMode": "Perspective", "fOV": 70.0}
    tmp = os.path.join(os.path.dirname(os.path.abspath(a.out)), "_cmp")
    os.makedirs(tmp, exist_ok=True)
    tiles = []
    for row, item in enumerate(a.clips):
        path, times = item.split("@")
        raised, land = [float(x) for x in times.split(",")]
        name = path.rsplit("/", 1)[1]
        picks = [("start", 0.0), ("rising", raised / 2), ("t_raised", raised),
                 ("swing 1/3", raised + (land - raised) / 3), ("swing 2/3", raised + 2 * (land - raised) / 3),
                 ("t_land", land), ("+0.15 s", land + 0.15)]
        for label, t in picks:
            call(client.tool, "EditorToolset.ObjectToolset.SetProperties", {
                "instance": {"refPath": wife + ".SkeletalMeshComponent0"},
                "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                    "AnimToPlay": path + "." + name, "bSavedLooping": False, "bSavedPlaying": False,
                    "SavedPosition": t, "SavedPlayRate": 1.0}})})
            f = os.path.join(tmp, "%d_%s.png" % (row, label.replace(" ", "_").replace("/", "-").replace("+", "p")))
            call(client.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
                "world": world, "camera": cam, "mode": "Lit",
                "options": {"width": 1280, "height": 720, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=f)
            subprocess.run(["magick", f, "-crop", "440x400+560+150", "+repage", f], check=True)   # the middle of the player's frame, around her
            tiles.append((f, "%s  %s %.2fs" % (name, label, t)))
    args = ["magick", "montage"]
    for f, label in tiles:
        args += ["-label", label, f]
    args += ["-tile", "7x", "-geometry", "+2+2", "-pointsize", "13", "-background", "#222", "-fill", "white", a.out]
    subprocess.run(args, check=True)
    print("sheet:", a.out)


if __name__ == "__main__":
    main()



