"""Write a body's reference skeleton to AsCharged/Poses/<body>_skeleton.json, for the pose solver.

  python AsCharged/Scripts/dump_skeleton.py --body wife

Reads it from the pose dummy in the open level (the actor labelled PoseDummy_<body>).
Written during the jam (2026-11-12).
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, "tools"))
import bake_poses  # noqa: E402
import uemcp  # noqa: E402


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--body", required=True, choices=sorted(bake_poses.BODIES))
    opts = parser.parse_args()
    client = uemcp.Client(timeout=120)
    actor = bake_poses.dummy_path(client, opts.body)
    data = client.python(os.path.join(REPO, "tools", "pose", "ue_dump_skeleton.py"), {"component": actor + ".SkeletalMeshComponent0"})
    target = os.path.join(REPO, bake_poses.BODIES[opts.body]["skeleton"])
    with open(target, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=1)
    root_scale = data["bones"][0]["scale"]
    print(f"{opts.body}: {len(data['bones'])} bones, root scale {root_scale}, written to {target}")


if __name__ == "__main__":
    main()
