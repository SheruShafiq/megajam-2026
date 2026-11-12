"""Read a skinned GLB with plain Python and report how its hands are weighted: for every finger bone, how many
vertices it moves (with any weight, and as their main bone). A hand whose fingers move nothing is one block.

  python Handoff/held/scripts/glb_finger_weights.py <body.glb> [<body2.glb> ...]

No Blender, no engine: the GLB's JSON chunk and its buffer are read directly (numpy for the arrays).
Written during the jam (2026-11-12).
"""
import json
import struct
import sys

import numpy as np

COMP = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def load(path):
    data = open(path, "rb").read()
    magic, version, length = struct.unpack_from("<4sII", data, 0)
    assert magic == b"glTF", "not a GLB"
    off, doc, binary = 12, None, None
    while off < length:
        clen, ctype = struct.unpack_from("<II", data, off)
        chunk = data[off + 8:off + 8 + clen]
        if ctype == 0x4E4F534A:
            doc = json.loads(chunk)
        elif ctype == 0x004E4942:
            binary = chunk
        off += 8 + clen
    return doc, binary


def accessor(doc, binary, index):
    acc = doc["accessors"][index]
    view = doc["bufferViews"][acc["bufferView"]]
    dtype = np.dtype(COMP[acc["componentType"]])
    n, w = acc["count"], WIDTH[acc["type"]]
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    stride = view.get("byteStride", dtype.itemsize * w)
    raw = np.frombuffer(binary, dtype=np.uint8, count=stride * (n - 1) + dtype.itemsize * w, offset=start)
    rows = np.lib.stride_tricks.as_strided(raw, shape=(n, dtype.itemsize * w), strides=(stride, 1))
    out = np.ascontiguousarray(rows).view(dtype).reshape(n, w)
    if acc.get("normalized") and dtype != np.float32:
        out = out.astype(np.float32) / np.iinfo(dtype).max
    return out


def report(path):
    doc, binary = load(path)
    skin = doc["skins"][0]
    names = [doc["nodes"][j].get("name", str(j)) for j in skin["joints"]]
    any_count = np.zeros(len(names), int)
    main_count = np.zeros(len(names), int)
    for mesh in doc["meshes"]:
        for prim in mesh["primitives"]:
            a = prim["attributes"]
            if "JOINTS_0" not in a:
                continue
            joints = accessor(doc, binary, a["JOINTS_0"]).astype(int)
            weights = accessor(doc, binary, a["WEIGHTS_0"]).astype(np.float32)
            for k in range(joints.shape[1]):
                mask = weights[:, k] > 0.05
                np.add.at(any_count, joints[mask, k], 1)
            main = joints[np.arange(len(joints)), weights.argmax(axis=1)]
            np.add.at(main_count, main, 1)
    print("== %s: %d joints" % (path, len(names)))
    for side in ("l", "r"):
        row = []
        for finger in ("thumb", "index", "middle", "ring", "pinky"):
            for i in (1, 2, 3):
                n = "%s_0%d_%s" % (finger, i, side)
                if n in names:
                    j = names.index(n)
                    row.append("%s %d/%d" % (n[:-2], main_count[j], any_count[j]))
        hand = names.index("hand_" + side) if "hand_" + side in names else None
        print("  hand_%s main/any: %s | fingers: %s" % (side, "%d/%d" % (main_count[hand], any_count[hand]) if hand is not None else "-", ", ".join(row)))


for p in sys.argv[1:]:
    report(p)
