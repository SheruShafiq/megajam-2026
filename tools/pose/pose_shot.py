"""Solve pose specs, write them to an AnimSequence in the open editor, and photograph the result.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.

  python tools/pose/pose_shot.py --skeleton skel.json --mesh /Game/.../SKM_X --actor "<level actor path>"
         --poses poses.json --out <folder> [--views side,front] [--folder /Game/_Poses]

poses.json: {"name": "A_Name", "fps": 30, "poses": [ {<pose spec>}, ... ]}   (see posekit.py)
The actor is a SkeletalMeshActor already in the level, facing +Y. Each pose becomes one key; the
actor is frozen on each key in turn and captured from each view, so the files written are
<out>/<name>_k<key>_<view>.png. The side view is the duel view: the character faces screen-right.
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import posekit  # noqa: E402
import uemcp  # noqa: E402

VIEWS = {  # camera offset from the actor (cm), rotation, and how wide an orthographic frame to use
    "side": {"offset": (-600.0, 0.0, 95.0), "rotation": {"pitch": 0.0, "yaw": 0.0, "roll": 0.0}},
    "front": {"offset": (0.0, 600.0, 95.0), "rotation": {"pitch": 0.0, "yaw": -90.0, "roll": 0.0}},
    "back": {"offset": (0.0, -600.0, 95.0), "rotation": {"pitch": 0.0, "yaw": 90.0, "roll": 0.0}},
    "top": {"offset": (0.0, 0.0, 700.0), "rotation": {"pitch": -90.0, "yaw": 90.0, "roll": 0.0}},
}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--skeleton", required=True)
    parser.add_argument("--mesh", required=True)
    parser.add_argument("--actor", required=True)
    parser.add_argument("--poses", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--views", default="side,front")
    parser.add_argument("--folder", default="/Game/_PoseProbe")
    parser.add_argument("--width", type=float, default=300.0, help="orthographic frame width in cm")
    parser.add_argument("--size", type=int, default=768, help="image edge in pixels")
    parser.add_argument("--mode", default="Lit")
    opts = parser.parse_args()

    with open(opts.poses, "r", encoding="utf-8") as handle:
        job = json.load(handle)
    skeleton = posekit.Skeleton.load(opts.skeleton)
    solved = [posekit.solve(skeleton, spec) for spec in job["poses"]]
    for number, pose in enumerate(solved):
        for note in pose.notes:
            print(f"pose {number}: {note}")
    keys = solved if len(solved) > 1 else solved * 2  # an AnimSequence needs at least two keys
    bones = {name: {"pos": [list(pose.local_pos[i]) for pose in keys], "rot": [list(pose.local_rot[i]) for pose in keys]}
             for i, name in enumerate(skeleton.names)}

    client = uemcp.Client()
    fps = job.get("fps", 30)
    written = client.python(os.path.join(HERE, "ue_write_anim.py"),
                            {"mesh": opts.mesh, "folder": opts.folder, "name": job["name"], "fps": fps, "bones": bones})
    print("anim:", written)

    worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world_ref = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    place = client.tool("EditorToolset.ActorToolset.GetActorTransform", {"actor": {"refPath": opts.actor}})
    origin = place["translation"]
    os.makedirs(opts.out, exist_ok=True)
    component = opts.actor + ".SkeletalMeshComponent0"
    for number in range(len(solved)):
        client.tool("EditorToolset.ObjectToolset.SetProperties", {
            "instance": {"refPath": component},
            "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                "AnimToPlay": written["asset"], "bSavedLooping": False, "bSavedPlaying": False,
                "SavedPosition": number / fps, "SavedPlayRate": 1.0}})})
        for view in opts.views.split(","):
            setup = VIEWS[view]
            camera = {"location": {"x": origin["x"] + setup["offset"][0], "y": origin["y"] + setup["offset"][1],
                                   "z": origin["z"] + setup["offset"][2]},
                      "rotation": setup["rotation"], "projectionMode": "Orthographic", "orthoWidth": opts.width}
            target = os.path.join(opts.out, f"{job['name']}_k{number}_{view}.png")
            client.tool("SceneCaptureToolset.SceneCaptureToolset.Capture", {
                "world": world_ref, "camera": camera, "mode": opts.mode,
                "options": {"width": opts.size, "height": opts.size, "screenPercentage": 1.0, "visualizationSubMode": ""}},
                save_to=target)
            print("frame:", target)


if __name__ == "__main__":
    main()
