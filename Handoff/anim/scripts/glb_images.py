"""Save the images embedded in a GLB to a folder (plain Python), for looking at or editing a texture.

  python Handoff/anim/scripts/glb_images.py <in.glb> <out_dir>

Written during the jam (2026-11-13).
"""
import json
import os
import struct
import sys

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
d = open(src, "rb").read()
n = struct.unpack_from("<I", d, 12)[0]
j = json.loads(d[20:20 + n])
off = 20 + n
blen = struct.unpack_from("<I", d, off)[0]
binary = d[off + 8:off + 8 + blen]
for i, im in enumerate(j.get("images", [])):
    bv = j["bufferViews"][im["bufferView"]]
    data = binary[bv.get("byteOffset", 0):bv.get("byteOffset", 0) + bv["byteLength"]]
    ext = ".png" if im.get("mimeType") == "image/png" else ".jpg"
    name = (im.get("name") or "image_%d" % i) + ext
    open(os.path.join(out, name), "wb").write(data)
    print(name, len(data))
