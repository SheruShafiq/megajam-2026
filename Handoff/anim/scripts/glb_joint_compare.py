"""Compare two skinned GLBs joint by joint: local rotation (degrees apart) and local translation (cm apart).

  python Handoff/anim/scripts/glb_joint_compare.py <a.glb> <b.glb> [--all]

Used to prove that a body passes through Blender (import, edit, export) with the joint axes it came in with, so
clips baked on the old skeleton still mean the same thing. Written during the jam (2026-11-12).
"""
import json
import math
import struct
import sys


def nodes(path):
    d = open(path, "rb").read()
    n = struct.unpack_from("<I", d, 12)[0]
    j = json.loads(d[20:20 + n])
    joints = j["skins"][0]["joints"]
    out = {}
    for i in joints:
        nd = j["nodes"][i]
        out[nd.get("name")] = (nd.get("rotation", [0, 0, 0, 1]), nd.get("translation", [0, 0, 0]))
    return out


def angle(q1, q2):
    dot = abs(sum(a * b for a, b in zip(q1, q2)))
    return math.degrees(2 * math.acos(min(1.0, dot)))


a, b = nodes(sys.argv[1]), nodes(sys.argv[2])
rows = []
for name in a:
    if name in b:
        rows.append((angle(a[name][0], b[name][0]), math.dist(a[name][1], b[name][1]) * 100, name))
rows.sort(reverse=True)
print("joints in both: %d (only in a: %s; only in b: %s)" % (len(rows), sorted(set(a) - set(b)), sorted(set(b) - set(a))))
for r in rows[: (len(rows) if "--all" in sys.argv else 12)]:
    print("  %-24s rot %6.2f deg  pos %6.2f cm" % (r[2], r[0], r[1]))
