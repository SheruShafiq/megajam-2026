"""Batch 2: each solved clip to a BVH facing the right way, cut to its moving part (or whole, for holds), measured,
and filmed as the solved figure beside its video. Scratch driver for Handoff/anim/vidmo's own scripts."""
import json
import os
import re
import subprocess
import sys

PY = "D:/t/gemx/repo/.venv/Scripts/python.exe"
REPO = "D:/code/UnrealGameJam"
V = REPO + "/Handoff/anim/vidmo"
W = "D:/t/vidmo2"
WHOLE = {"axon_aim": (0.0, 5.0), "clyde_over_her": (0.0, 5.0), "clyde_match": (0.2, 6.0), "clyde_fire": (0.1, 4.0)}
man = json.load(open(V + "/set_batch2.json"))
out = []
for c in man["clips"]:
    n = c["name"]
    if not os.path.exists("%s/%s_motion.pt" % (W, n)):
        print(n, "not solved"); continue
    r = subprocess.run([PY, V + "/gem_to_bvh_cam.py", "%s/%s_motion.pt" % (W, n), "--out", "%s/full_%s" % (W, n), "--face", c["face"]],
                       capture_output=True, text=True, stdin=subprocess.DEVNULL)
    m = subprocess.run([PY, V + "/measure.py", "%s/full_%s.npz" % (W, n)], capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout
    if n in WHOLE:
        s, e = WHOLE[n]
    else:
        g = re.search(r"suggested cut ([\d.]+) to ([\d.]+)", m)
        s, e = (float(g.group(1)), float(g.group(2))) if g else (0.0, float(c["seconds"]))
    os.makedirs(W + "/cut", exist_ok=True)
    r2 = subprocess.run([PY, V + "/gem_to_bvh_cam.py", "%s/%s_motion.pt" % (W, n), "--out", "%s/cut/vidmo_%s" % (W, n), "--face", c["face"],
                         "--start", str(s), "--end", str(e)], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    ok = "BVH against GEM-X joints: body worst 0.000" in r2.stdout
    m2 = subprocess.run([PY, V + "/measure.py", "%s/cut/vidmo_%s.npz" % (W, n)], capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout
    subprocess.run([PY, V + "/stick_film.py", "%s/cut/vidmo_%s.npz" % (W, n), "%s/v_%s/00_output.mp4" % (W, n), "%s/cut/sticks_%s.mp4" % (W, n),
                    "--t0", str(s)], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    c["cut_s"] = [s, e]; c["bvh"] = "vidmo_%s.bvh" % n; c["clip"] = "Vid_" + "".join(p.capitalize() for p in n.split("_"))
    c["measured"] = [l.strip() for l in m2.splitlines()[1:6]]
    out.append(n)
    print("== %s cut %.2f-%.2f  bvh ok %s" % (n, s, e, ok))
    print(m2)
    sys.stdout.flush()
json.dump(man, open(V + "/set_batch2.json", "w"), indent=1)
print("done:", " ".join(out))
