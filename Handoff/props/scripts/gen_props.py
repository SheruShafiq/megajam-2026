"""Generate furniture with Hyper3D Rodin and fit each piece to the set, one command per list of pieces.

  python Handoff/props/scripts/gen_props.py --pieces Handoff/props/pieces.json --only Wardrobe,Chair

For each piece in pieces.json ({"Name": {"prompt", "size": [x, y, z] cm, "yaw" or "tall_end", "replaces",
"place", "set"}}): one Rodin generate (Gen-2.5-Medium, Raw, 8,000 faces, GLB), wait, download into
D:/t/gen/rodin_props/<Name>/, fit it with fit_generated.py (size, origin, facing, about 3,000 triangles),
render a plain picture, and log the call with the credit balance before and after to
Handoff/props/rodin_log.jsonl. One attempt per run: nothing is retried. It stops before spending if the
balance is under --floor (default 100) or the session's spend would pass --ceiling (default 40).
Written during the jam (2026-11-12).
"""
import argparse
import datetime as dt
import json
import os
import shutil
import subprocess
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
BLENDER = r"C:\Program Files\Blender Foundation\Blender 5.1\blender.exe"
LOG = os.path.join(REPO, "Handoff", "props", "rodin_log.jsonl")
WORK = r"D:\t\gen\rodin_props"


def cli():
    shim = shutil.which("hyper3d")
    entry = os.path.join(os.path.dirname(shim), "node_modules", "@hyper3d", "cli", "dist", "index.js")
    return [shutil.which("node"), entry]


def hyper3d(args, timeout=900):
    env = dict(os.environ, HYPER3D_UPDATE_CHECK="0")
    p = subprocess.run(cli() + args + ["--output", "json"], capture_output=True, text=True, encoding="utf-8",
                       errors="replace", timeout=timeout, env=env)
    if p.returncode != 0:
        raise SystemExit("hyper3d %s failed: %s" % (args[0], (p.stderr or p.stdout)[:500]))
    return json.loads(p.stdout)


def wait_for_game():
    """Hold while the packaged game (AsCharged-Win64-Shipping.exe) runs: its self-plays measure frame times."""
    import time
    while True:
        p = subprocess.run(["tasklist", "/FI", "IMAGENAME eq AsCharged-Win64-Shipping.exe", "/NH"], capture_output=True, text=True)
        if "AsCharged-Win64-Shipping.exe" not in p.stdout:
            return
        time.sleep(20)


def balance():
    w = hyper3d(["auth", "status"])["wallet"]
    return float(w.get("subscription_balance") or 0) + float(w.get("balance") or 0)


def spent_so_far():
    if not os.path.exists(LOG):
        return 0.0
    return sum(json.loads(l).get("cost_estimate", 0.5) for l in open(LOG, encoding="utf-8") if l.strip())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pieces", required=True)
    ap.add_argument("--only", required=True)
    ap.add_argument("--floor", type=float, default=100.0)
    ap.add_argument("--ceiling", type=float, default=40.0)
    a = ap.parse_args()
    pieces = json.load(open(a.pieces, encoding="utf-8-sig"))
    for name in a.only.split(","):
        piece = pieces[name]
        have = balance()
        if have - 0.5 < a.floor:
            raise SystemExit("Stopping: the balance (%.1f) would fall under %.0f." % (have, a.floor))
        if spent_so_far() + 0.5 > a.ceiling:
            raise SystemExit("Stopping: this would pass the ceiling of %.0f credits." % a.ceiling)
        sub = hyper3d(["generate", "--prompt", piece["prompt"], "--tier", "Gen-2.5-Medium", "--mesh-mode", "Raw",
                       "--quality", "8000", "--format", "glb"])
        gid = sub["generation_id"]
        entry = {"time": dt.datetime.now().isoformat(timespec="seconds"), "piece": name, "set": piece.get("set"),
                 "prompt": piece["prompt"], "generation_id": gid, "balance_before": have, "cost_estimate": 0.5}
        print("%s: submitted %s" % (name, gid), flush=True)
        st = hyper3d(["poll", gid, "--timeout", "600"], timeout=700)
        if st.get("status") != "completed":
            entry["status"] = st.get("status")
            open(LOG, "a", encoding="utf-8").write(json.dumps(entry) + "\n")
            raise SystemExit("%s: generation %s is %s; not retried." % (name, gid, st.get("status")))
        res = hyper3d(["result", gid])
        work = os.path.join(WORK, name)
        os.makedirs(work, exist_ok=True)
        src = None
        for f in res.get("files", []):
            path = os.path.join(work, os.path.basename(f["name"]))
            with urllib.request.urlopen(f["url"], timeout=300) as r, open(path, "wb") as fh:
                shutil.copyfileobj(r, fh)
            if f["name"].endswith("pbr.glb"):
                src = path
        src = src or path
        out = os.path.join(REPO, "Handoff", "props", "generated", "SM_%s.glb" % name)
        pic = os.path.join(REPO, "Handoff", "props", "sheet", "SM_%s_Gen.png" % name)
        cmd = [BLENDER, "--background", "--python", os.path.join(HERE, "fit_generated.py"), "--", src, out,
               "--name", name, "--size"] + [str(v) for v in piece["size"]] + ["--tris", str(piece.get("tris", 3000)),
               "--slot", name, "--render", pic]
        if piece.get("tall_end"):
            cmd += ["--tall-end", piece["tall_end"]]
        if piece.get("yaw"):
            cmd += ["--yaw", str(piece["yaw"])]
        wait_for_game()   # the Blender fit renders: never while the packaged game measures its frame rate
        fit = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
        lines = [l for l in fit.stdout.splitlines() if l.startswith("FIT")]
        entry.update({"status": "completed", "balance_after": balance(), "fit": lines, "file": os.path.relpath(out, REPO)})
        open(LOG, "a", encoding="utf-8").write(json.dumps(entry) + "\n")
        print("%s: %s | balance %.1f" % (name, " | ".join(lines), entry["balance_after"]), flush=True)


if __name__ == "__main__":
    main()
