"""The art test picture: the current accused beside a new one, same light, plus close-ups and motion.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/art_sheet.py --old Accused --new AccusedV2 --out Handoff/art/accused_art_test.png

Rows: (1) both standing in the idle, plain light, front three-quarter; (2) the same in the dark with one warm
lamp; (3) close-ups of face and right hand of each, warm lamp; (4) the new body in motion: walk and the cut,
four frames each. Same camera for both bodies (each stands at its own spot, framed the same way).
Written during the jam (2026-11-12).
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
    if a.get_actor_label().startswith(("RoomStage_", "PropStage_", "AnimStage_", "Duel_", "ArtStage_")):
        eas.destroy_actor(a)
cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
floor = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -15), unreal.Rotator(0, 0, 0))
floor.set_actor_label("ArtStage_Floor")
floor.static_mesh_component.set_static_mesh(cube)
floor.set_actor_scale3d(unreal.Vector(12, 12, 0.3))
floor.static_mesh_component.set_material(0, unreal.EditorAssetLibrary.load_asset("/Game/Look/MI_FloorWood"))
out = {}
for label, body, x in ARGS["bodies"]:
    a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(x, 0, 0), unreal.Rotator(roll=0, pitch=0, yaw=180))
    a.set_actor_label("ArtStage_" + label)
    a.skeletal_mesh_component.set_skeletal_mesh_asset(unreal.EditorAssetLibrary.load_asset(
        "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (body, body.lower(), body)))
    out[label] = a.get_path_name()
out
'''


def look(at, target, fov):
    d = [target[i] - at[i] for i in range(3)]
    return {"location": {"x": at[0], "y": at[1], "z": at[2]},
            "rotation": {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0},
            "projectionMode": "Perspective", "fOV": fov}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--old", default="Accused")
    ap.add_argument("--new", default="AccusedV2")
    ap.add_argument("--more", default="", help="more bodies to stand beside them, comma-separated")
    ap.add_argument("--motion", default="", help="which body shows the walk and the cut (default --new)")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    c = uemcp.Client(timeout=600)

    def call(fn, *args, **kw):
        for _ in range(60):
            try:
                return fn(*args, **kw)
            except RuntimeError as e:
                if "slow task" not in str(e):
                    raise
                time.sleep(10)

    stage = os.path.join(os.environ.get("TEMP", "."), "art_stage.py")
    open(stage, "w", encoding="utf-8").write(STAGE)
    names = [a.old, a.new] + [m for m in a.more.split(",") if m]
    bodies = [[n, n, (i - (len(names) - 1) / 2.0) * 260.0] for i, n in enumerate(names)]
    actors = call(c.python, stage, {"bodies": bodies})
    world = next(w["world"] for w in call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {}) if w["worldType"] == "Editor")
    lamp = os.path.join(REPO, "Handoff", "props", "scripts", "ue_lamp_shot.py")
    tmp = os.path.join(os.path.dirname(os.path.abspath(a.out)), "_art")
    os.makedirs(tmp, exist_ok=True)

    def pose(label, body, clip, t):
        call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
            "instance": {"refPath": actors[label] + ".SkeletalMeshComponent0"},
            "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                "AnimToPlay": "/Game/Anim/%s/A_%s.A_%s" % (body, clip, clip), "bSavedLooping": False,
                "bSavedPlaying": False, "SavedPosition": t, "SavedPlayRate": 1.0}})})

    def snap(name, cam, w=560, h=700):
        path = os.path.join(tmp, name + ".png")
        call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
            "world": world, "camera": cam, "mode": "Lit",
            "options": {"width": w, "height": h, "screenPercentage": 1.0, "visualizationSubMode": ""}}, save_to=path)
        return path

    rows = []
    for label, body, x in bodies:
        pose(label, body, "Idle", 1.0)
    # Each body faces -Y (the mesh faces +Y at yaw 0, so yaw 180): the camera stands in front, a little to its side.
    def full(x):
        return look((x + 140, -330, 150), (x, 0, 95), 42)

    # Where each body's head and right hand really are in the idle at 1.0 s (component space; the actor is
    # turned 180 degrees, so world = (x - cx, -cy, cz)).
    where = {}
    probe = os.path.join(os.environ.get("TEMP", "."), "art_bones.py")
    open(probe, "w", encoding="utf-8").write(
        "import unreal\nout = {}\nfor body in ARGS['bodies']:\n"
        "    anim = unreal.EditorAssetLibrary.load_asset('/Game/Anim/%s/A_Idle' % body)\n"
        "    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, 1.0, unreal.AnimPoseEvaluationOptions())\n"
        "    g = lambda b: unreal.AnimPoseExtensions.get_bone_pose(p, b, unreal.AnimPoseSpaces.WORLD).translation\n"
        "    h, r = g('head'), g('hand_r')\n"
        "    out[body] = [[h.x, h.y, h.z], [r.x, r.y, r.z]]\nout\n")
    bones = call(c.python, probe, {"bodies": [b[1] for b in bodies]})
    for label, body, x in bodies:
        (hx, hy, hz), (rx, ry, rz) = bones[body]
        where[x] = ((x - hx, -hy, hz), (x - rx, -ry, rz))

    def face(x):
        hx, hy, hz = where[x][0]
        return look((hx + 14, hy - 62, hz + 10), (hx, hy, hz + 7), 26)

    def hand(x, side):
        rx, ry, rz = where[x][1]
        return look((rx + 22, ry - 48, rz + 6), (rx, ry, rz - 6), 30)

    # Plain light: the full figures, and the hands (so they can be judged).
    call(c.python, lamp, {"dark": False})
    rows.append([snap("full_%s_plain" % lab, full(x)) for lab, body, x in bodies])
    hands = [snap("hand_%s" % lab, hand(x, 1), 420, 420) for lab, body, x in bodies]
    # The dark: the same warm lamp in the same place relative to each body, one body at a time (a fair comparison).
    fulls, faces = [], []
    for lab, body, x in bodies:
        call(c.python, lamp, {"dark": True, "lamp": [x + 70, -190, 220], "candela": 70})
        fulls.append(snap("full_%s_dark" % lab, full(x)))
        faces.append(snap("face_%s" % lab, face(x), 420, 420))
    rows += [fulls, faces, hands]
    call(c.python, lamp, {"dark": False})
    strip = []
    for clip, length in (("Walk_F", 1.5), ("Atk_Cut", 1.5)):
        for k in range(4):
            t = [0.0, 0.375, 0.75, 1.125][k] if clip == "Walk_F" else [0.0, 0.33, 0.45, 0.52][k]
            mover = a.motion or a.new
            pose(mover, mover, clip, t)
            strip.append(snap("move_%s_%d" % (clip, k), full(next(x for lab, body, x in bodies if lab == mover)), 360, 450))
    sheets = []
    for i, row in enumerate(rows):
        p = os.path.join(tmp, "row%d.png" % i)
        subprocess.run(["magick"] + row + ["-resize", "x420", "+append", p], check=True)
        sheets.append(p)
    p = os.path.join(tmp, "row_motion.png")
    subprocess.run(["magick"] + strip + ["-resize", "x300", "+append", p], check=True)
    sheets.append(p)
    subprocess.run(["magick"] + sheets + ["-background", "#151517", "-gravity", "center", "-append", a.out], check=True)
    print("sheet:", a.out)


if __name__ == "__main__":
    main()




