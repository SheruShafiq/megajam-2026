"""Do a skinned GLB's finger bones sit inside the fingers they move? For each finger bone of the right hand: the
bone's bind position (from its inverse bind matrix) and the centroid of the vertices it is the main bone of, and the
distance between them, in cm. A bone a few centimetres outside its finger turns that finger about the wrong point:
the curl then swings the finger sideways instead of closing it.

  python Handoff/held/scripts/glb_bone_fit.py <body.glb> [<body2.glb> ...] [--side r]

Reads the GLB with plain numpy (glb_finger_weights.py's reader). Positions in the GLB's own frame (metres -> cm).
Written during the jam (2026-11-12).
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib.util  # noqa: E402

spec = importlib.util.spec_from_file_location("gfw", os.path.join(os.path.dirname(os.path.abspath(__file__)), "glb_finger_weights.py"))
gfw = importlib.util.module_from_spec(spec)
_argv = sys.argv
sys.argv = [sys.argv[0]]
spec.loader.exec_module(gfw)
sys.argv = _argv


def report(path, side):
    doc, binary = gfw.load(path)
    skin = doc["skins"][0]
    names = [doc["nodes"][j].get("name", str(j)) for j in skin["joints"]]
    ibm = gfw.accessor(doc, binary, skin["inverseBindMatrices"]).reshape(-1, 4, 4)
    bind = [np.linalg.inv(m.T) for m in ibm]           # glTF stores column-major
    sums = np.zeros((len(names), 3))
    cnt = np.zeros(len(names))
    for mesh in doc["meshes"]:
        for prim in mesh["primitives"]:
            a = prim["attributes"]
            if "JOINTS_0" not in a:
                continue
            pos = gfw.accessor(doc, binary, a["POSITION"]).astype(np.float64)
            joints = gfw.accessor(doc, binary, a["JOINTS_0"]).astype(int)
            weights = gfw.accessor(doc, binary, a["WEIGHTS_0"]).astype(np.float32)
            main = joints[np.arange(len(joints)), weights.argmax(axis=1)]
            np.add.at(sums, main, pos)
            np.add.at(cnt, main, 1)
    print("== %s (%s hand), cm" % (path, side))
    worst = 0.0
    for finger in ("thumb", "index", "middle", "ring", "pinky"):
        for i in (1, 2, 3):
            n = "%s_0%d_%s" % (finger, i, side)
            if n not in names:
                continue
            j = names.index(n)
            b = bind[j][:3, 3] * 100
            c = sums[j] / max(cnt[j], 1) * 100
            # the next bone down the finger: the segment the vertices should lie along
            nxt = "%s_0%d_%s" % (finger, i + 1, side)
            if nxt in names:
                e = bind[names.index(nxt)][:3, 3] * 100
                ab = e - b
                t = max(0.0, min(1.0, float(np.dot(c - b, ab) / max(np.dot(ab, ab), 1e-9))))
                off = float(np.linalg.norm(c - (b + ab * t)))
            else:
                off = float(np.linalg.norm(c - b))
            worst = max(worst, off)
            print("  %-12s bone %s  vertex centroid %s  off its segment %.1f" % (n, np.round(b, 1), np.round(c, 1), off))
    print("  worst %.1f cm" % worst)


side = "r"
if "--side" in sys.argv:
    side = sys.argv[sys.argv.index("--side") + 1]
for p in [x for x in sys.argv[1:] if x.endswith(".glb")]:
    report(p, side)
