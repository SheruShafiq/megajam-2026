"""Bake a pose set onto a body: solve every named pose, write them as the keys of one AnimSequence
(the body's pose library), write the matching C++ enum, and photograph every pose side-on in one sheet.

  python AsCharged/Scripts/bake_poses.py --set AsCharged/Poses/fighter.json --body accused [--only Parry,Deflect] [--no-shots]

The pose set is the source of truth: the game shows pose N by seeking the library to key N, and the
generated header (Source/AsCharged/ACPoses.h) names the keys. Animation in this game is stepped:
a move is a few held poses, so "animating" is writing poses here and timing them in code.

A pose is a posekit spec (positions are [forward, left, up] in cm) plus three conveniences:
  "like": "Name"      start from another pose and override parts of it
  "mirror": "Name"    the left/right mirror image of another pose
  "legs": "A", "upper": "B"   hips and feet from A; chest, head, hands and fingers from B

Written during the jam (2026-11-12).
"""
import argparse
import copy
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, os.path.join(REPO, "tools", "pose"))
import posekit  # noqa: E402
import sheet  # noqa: E402
import uemcp  # noqa: E402

BODIES = {
    # name: skeleton dump, mesh object path, library asset name, folder. The pose dummy in the level
    # is the actor labelled PoseDummy_<name> (make_greybox.py places it).
    "accused": {
        "skeleton": "AsCharged/Poses/accused_skeleton.json",
        "mesh": "/Game/Characters/Accused/accused_ue/SkeletalMeshes/SK_Accused.SK_Accused",
        "anim": "A_Accused_Poses",
        "folder": "/Game/Characters/Accused/Anims",
    },
    "wife": {
        "skeleton": "AsCharged/Poses/wife_skeleton.json",
        "mesh": "/Game/Characters/Wife/wife_ue/SkeletalMeshes/SK_Wife.SK_Wife",
        "anim": "A_Wife_Poses",
        "folder": "/Game/Characters/Wife/Anims",
    },
    "brother": {
        "skeleton": "AsCharged/Poses/brother_skeleton.json",
        "mesh": "/Game/Characters/Brother/brother_ue/SkeletalMeshes/SK_Brother.SK_Brother",
        "anim": "A_Brother_Poses",
        "folder": "/Game/Characters/Brother/Anims",
    },
    "faceless": {
        "skeleton": "AsCharged/Poses/faceless_skeleton.json",
        "mesh": "/Game/Characters/Faceless/faceless_ue/SkeletalMeshes/SK_Faceless.SK_Faceless",
        "anim": "A_Faceless_Poses",
        "folder": "/Game/Characters/Faceless/Anims",
    },
}

FIND_DUMMY = """
import unreal
found = ""
for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if actor.get_actor_label() == LABEL:
        found = actor.get_path_name()
found
"""


def dummy_path(client, body_name):
    path = os.path.join(os.environ.get("TEMP", "."), "ac_find_dummy.py")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("LABEL = " + repr("PoseDummy_" + body_name) + "\n" + FIND_DUMMY)
    found = client.python(path, {})
    if not found:
        raise SystemExit("no actor labelled PoseDummy_" + body_name + " in the open level (run make_greybox.py)")
    return found


LEG_PARTS = ("root", "hips", "foot_l", "foot_r")
UPPER_PARTS = ("chest", "head", "hand_l", "hand_r", "fingers_l", "fingers_r")


def mirror_spec(spec):
    out = {}
    for key, value in spec.items():
        if key.endswith("_l"):
            key = key[:-2] + "_r"
        elif key.endswith("_r"):
            key = key[:-2] + "_l"
        if isinstance(value, dict):
            value = dict(value)
            for vec in ("pos", "pole", "aim", "palm", "blade", "fingers"):
                if vec in value:
                    value[vec] = [value[vec][0], -value[vec][1], value[vec][2]]
            for angle in ("yaw", "roll"):
                if angle in value:
                    value[angle] = -value[angle]
        out[key] = value
    return out


def resolve(poses):
    """Expand like / mirror / legs+upper into plain specs, in file order."""
    done = {}
    for entry in poses:
        entry = dict(entry)
        name = entry.pop("name")
        entry.pop("note", None)
        if "mirror" in entry:
            spec = mirror_spec(done[entry.pop("mirror")])
        elif "legs" in entry or "upper" in entry:
            spec = {}
            legs, upper = done[entry.pop("legs")], done[entry.pop("upper")]
            for part in LEG_PARTS:
                if part in legs:
                    spec[part] = copy.deepcopy(legs[part])
            for part in UPPER_PARTS:
                if part in upper:
                    spec[part] = copy.deepcopy(upper[part])
        elif "like" in entry:
            spec = copy.deepcopy(done[entry.pop("like")])
        else:
            spec = {}
        for key, value in entry.items():
            if isinstance(value, dict) and isinstance(spec.get(key), dict):
                merged = {**spec[key], **value}
                spec[key] = {k: v for k, v in merged.items() if v is not None}   # null removes a setting
            else:
                spec[key] = value
        done[name] = spec
    return done


def grip_lines(skeleton):
    lines = ["", "// Where a held thing sits in each hand bone's space (thing +X out of the thumb side, +Z along the fingers)."]
    for side, label in (("r", "Right"), ("l", "Left")):
        pos, rot = skeleton.grip(side)
        lines.append(f"inline const FTransform ACGrip{label}(FQuat({rot[0]:.6f}, {rot[1]:.6f}, {rot[2]:.6f}, {rot[3]:.6f}), "
                     f"FVector({pos[0]:.3f}, {pos[1]:.3f}, {pos[2]:.3f}));")
    return lines


def write_header(names, fps, skeleton):
    path = os.path.join(REPO, "AsCharged", "Source", "AsCharged", "ACPoses.h")
    lines = [
        "// Written by Scripts/bake_poses.py from Poses/fighter.json. Do not edit by hand: bake again.",
        "#pragma once",
        "",
        '#include "CoreMinimal.h"',
        "",
        "/** Key N of a body's pose library holds pose N. */",
        "enum class EACPose : uint8",
        "{",
    ]
    lines += [f"\t{name}," for name in names]
    lines += ["\tCount,", "};", "", f"inline constexpr float ACPoseFps = {float(fps):.1f}f;"]
    lines += ["", "/** Pose names in key order, for things that are posed by name (level actors, tools). */",
              "inline const TCHAR* const ACPoseNames[] = {"]
    lines += [f'\tTEXT("{name}"),' for name in names]
    lines += ["};", "", "inline EACPose ACPoseByName(FName Name)", "{",
              "\tfor (int32 Index = 0; Index < static_cast<int32>(EACPose::Count); ++Index)", "\t{",
              "\t\tif (Name == ACPoseNames[Index])", "\t\t{", "\t\t\treturn static_cast<EACPose>(Index);", "\t\t}", "\t}",
              "\treturn static_cast<EACPose>(0);", "}"]
    lines += grip_lines(skeleton) + [""]
    text = "\n".join(lines)
    old = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
    if old != text:
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
        print("header: rewritten (compile before playing)")
    else:
        print("header: unchanged")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--set", required=True)
    parser.add_argument("--body", default="accused", choices=sorted(BODIES))
    parser.add_argument("--only", help="comma-separated pose names to photograph (all are always baked)")
    parser.add_argument("--no-shots", action="store_true")
    parser.add_argument("--header-only", action="store_true", help="write ACPoses.h and stop (needs no editor)")
    parser.add_argument("--out", help="folder for the sheet (default: devlog/poses)")
    parser.add_argument("--view", default="side", choices=["side", "front", "back"])
    parser.add_argument("--width", type=float, default=300.0)
    parser.add_argument("--size", type=int, default=384)
    parser.add_argument("--cols", type=int, default=8)
    opts = parser.parse_args()

    with open(opts.set, "r", encoding="utf-8") as handle:
        job = json.load(handle)
    fps = job.get("fps", 15)
    specs = resolve(job["poses"])
    names = list(specs)
    body = BODIES[opts.body]
    skeleton = posekit.Skeleton.load(os.path.join(REPO, body["skeleton"]))
    reference = posekit.Skeleton.load(os.path.join(REPO, BODIES["accused"]["skeleton"]))
    scale = skeleton.gpos_of(skeleton.map.pelvis)[2] / reference.gpos_of(reference.map.pelvis)[2]
    if abs(scale - 1.0) > 0.005:
        print(f"targets scaled by {scale:.3f} for this body (hip height against the accused's)")
        for spec in specs.values():
            for part in spec.values():
                if isinstance(part, dict) and "pos" in part:
                    part["pos"] = [value * scale for value in part["pos"]]

    if opts.header_only:
        write_header(names, fps, posekit.Skeleton.load(os.path.join(REPO, BODIES["accused"]["skeleton"])))
        return

    solved = []
    for name in names:
        pose = posekit.solve(skeleton, specs[name])
        for note in pose.notes:
            print(f"{name}: {note}")
        solved.append(pose)
    keys = solved if len(solved) > 1 else solved * 2
    bones = {bone: {"pos": [list(pose.local_pos[i]) for pose in keys], "rot": [list(pose.local_rot[i]) for pose in keys]}
             for i, bone in enumerate(skeleton.names)}

    client = uemcp.Client(timeout=300)
    written = client.python(os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                            {"mesh": body["mesh"], "folder": body["folder"], "name": body["anim"], "fps": fps, "bones": bones,
                             "save": True})
    print("library:", written["asset"], "keys:", written["keys"])
    if opts.body == "accused":
        write_header(names, fps, skeleton)
    if opts.no_shots:
        return

    views = {
        "side": ((-600.0, 0.0, 95.0), {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}),
        "front": ((0.0, 600.0, 95.0), {"pitch": 0.0, "yaw": -90.0, "roll": 0.0}),
        "back": ((0.0, -600.0, 95.0), {"pitch": 0.0, "yaw": 90.0, "roll": 0.0}),
    }
    offset, rotation = views[opts.view]
    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world_ref = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    actor = dummy_path(client, opts.body)
    origin = client.tool("EditorToolset.ActorToolset.GetActorTransform", {"actor": {"refPath": actor}})["translation"]
    out_dir = opts.out or os.path.join(REPO, "devlog", "poses")
    shots_dir = os.path.join(out_dir, "_shots")
    os.makedirs(shots_dir, exist_ok=True)
    wanted = opts.only.split(",") if opts.only else names
    frames, labels = [], []
    component = actor + ".SkeletalMeshComponent0"
    for name in wanted:
        number = names.index(name)
        client.tool("EditorToolset.ObjectToolset.SetProperties", {
            "instance": {"refPath": component},
            "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                "AnimToPlay": written["asset"], "bSavedLooping": False, "bSavedPlaying": False,
                "SavedPosition": number / fps, "SavedPlayRate": 1.0}})})
        camera = {"location": {"x": origin["x"] + offset[0], "y": origin["y"] + offset[1], "z": origin["z"] + offset[2]},
                  "rotation": rotation, "projectionMode": "Orthographic", "orthoWidth": opts.width}
        target = os.path.join(shots_dir, f"{opts.body}_{name}_{opts.view}.png")
        client.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {
            "world": world_ref, "camera": camera, "mode": "Unlit",
            "options": {"width": opts.size, "height": opts.size, "screenPercentage": 1.0, "visualizationSubMode": ""}},
            save_to=target)
        frames.append(target)
        labels.append(f"{number} {name}")
    suffix = "" if not opts.only else "_part"
    out = sheet.build(frames, os.path.join(out_dir, f"{opts.body}_{opts.view}{suffix}.png"), opts.cols, opts.size, labels, None)
    print("sheet:", out)


if __name__ == "__main__":
    main()
