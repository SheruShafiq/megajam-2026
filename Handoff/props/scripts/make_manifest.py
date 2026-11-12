"""Write a manifest of generated set pieces for the lead (the same fields as manifest_generated.json).

  python Handoff/props/scripts/make_manifest.py --set Bedroom2 --out Handoff/props/manifest_generated_bedroom2.json
  python Handoff/props/scripts/make_manifest.py --set Kitchen,Court --out Handoff/props/manifest_generated_kitchen_court.json

For every piece of the set(s) in pieces.json with a fitted file in generated/: file (relative to Handoff/props), size,
origin, slot, front, what it replaces, where it goes in the set, the prompt, the Rodin generation id (last completed
one in rodin_log.jsonl) and the fitted file's own measured size and triangle count (read from the GLB).
Written during the jam (2026-11-12).
"""
import argparse
import json
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
PROPS = os.path.dirname(HERE)


def glb_info(path):
    data = open(path, "rb").read()
    n = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20 + n])
    lo, hi, tris = [1e9] * 3, [-1e9] * 3, 0
    for m in doc["meshes"]:
        for p in m["primitives"]:
            a = doc["accessors"][p["attributes"]["POSITION"]]
            lo = [min(x, y) for x, y in zip(lo, a["min"])]
            hi = [max(x, y) for x, y in zip(hi, a["max"])]
            if "indices" in p:
                tris += doc["accessors"][p["indices"]]["count"] // 3
    # glTF is Y-up metres: Unreal x = gltf x, Unreal y = gltf z, Unreal z = gltf y (cm)
    size = [round((hi[0] - lo[0]) * 100, 1), round((hi[2] - lo[2]) * 100, 1), round((hi[1] - lo[1]) * 100, 1)]
    return size, tris, round(lo[1] * 100, 2)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    sets = a.set.split(",")
    pieces = json.load(open(os.path.join(PROPS, "pieces.json"), encoding="utf-8-sig"))
    gens = {}
    for line in open(os.path.join(PROPS, "rodin_log.jsonl"), encoding="utf-8"):
        if line.strip():
            e = json.loads(line)
            if e.get("status") == "completed":
                gens[e["piece"]] = e["generation_id"]
    out = {}
    for name, p in pieces.items():
        if not isinstance(p, dict) or p.get("set") not in sets:
            continue
        f = os.path.join(PROPS, "generated", "SM_%s.glb" % name)
        if not os.path.exists(f):
            out[name] = {"missing": True, "set": p["set"]}
            continue
        size, tris, floor = glb_info(f)
        pl = p.get("place")
        out[name] = {"file": "generated/SM_%s.glb" % name, "set": p["set"], "size_cm": p["size"], "measured_size_cm": size,
                     "origin": "middle of the footprint on the floor (lowest point z = %.1f cm)" % floor, "slot": name,
                     "front": p.get("front", "+Y"), "replaces": p.get("replaces", []),
                     "place_in_set": (None if pl is None else
                                      [{"at": q[:3], "yaw": q[3]} for q in pl] if isinstance(pl[0], list) else
                                      {"at": pl, "yaw": p.get("yaw_in_set", 0)}),
                     "fit_yaw": p.get("yaw", 0), "triangles": tris, "prompt": p["prompt"], "rodin_generation": gens.get(name),
                     "texture": "generated (kept), one material slot"}
        if p.get("note"):
            out[name]["note"] = p["note"]
    json.dump(out, open(a.out, "w", encoding="utf-8"), indent=1)
    print("wrote %s: %d pieces, missing %s" % (a.out, len(out), [k for k, v in out.items() if v.get("missing")]))


if __name__ == "__main__":
    main()
