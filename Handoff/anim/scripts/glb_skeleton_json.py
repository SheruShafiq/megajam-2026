"""Write a skinned GLB's skeleton as the JSON the pose tools read ({"bones": [{"name", "parent"}]}), for a body that
has no AsCharged/Poses/<body>_skeleton.json (a new body rigged in Handoff, not installed in the game).

  python Handoff/anim/scripts/glb_skeleton_json.py <body.glb> <out.json>

Written during the jam (2026-11-12).
"""
import json
import struct
import sys

d = open(sys.argv[1], "rb").read()
n = struct.unpack_from("<I", d, 12)[0]
j = json.loads(d[20:20 + n])
joints = j["skins"][0]["joints"]
parent = {}
for i, nd in enumerate(j["nodes"]):
    for c in nd.get("children", []):
        parent[c] = i
bones = [{"name": j["nodes"][i]["name"], "parent": j["nodes"][parent[i]]["name"] if i in parent and parent[i] in joints else "None"}
         for i in joints]
json.dump({"mesh": sys.argv[1], "bones": bones}, open(sys.argv[2], "w"), indent=1)
print("skeleton json: %d bones" % len(bones))
