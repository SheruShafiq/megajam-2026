"""One Rodin generate for a held object (Gen-2.5-High, Raw, 6,000 faces, GLB), as the four weapons were made.

  python Handoff/held/scripts/gen_held.py --name Knife

Reads the prompt from Handoff/held/pieces.json, downloads into D:/t/gen/held/<Name>/, logs the call with the
balance before and after to Handoff/held/rodin_log.jsonl. One attempt: nothing is retried. Stops before spending if
the balance would fall under --floor (default 82, a fifth of the jam's 412). Written during the jam (2026-11-12).
"""
import argparse
import datetime as dt
import json
import os
import sys
import urllib.request
import shutil

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "Handoff", "props", "scripts"))
from gen_props import balance, hyper3d  # noqa: E402

LOG = os.path.join(REPO, "Handoff", "held", "rodin_log.jsonl")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--floor", type=float, default=82.0)
    a = ap.parse_args()
    piece = json.load(open(os.path.join(REPO, "Handoff", "held", "pieces.json"), encoding="utf-8-sig"))[a.name]
    have = balance()
    if have - 0.5 < a.floor:
        raise SystemExit("Stopping: the balance (%.1f) would fall under %.0f." % (have, a.floor))
    sub = hyper3d(["generate", "--prompt", piece["prompt"], "--tier", "Gen-2.5-High", "--mesh-mode", "Raw",
                   "--quality", "6000", "--format", "glb"])
    gid = sub["generation_id"]
    entry = {"time": dt.datetime.now().isoformat(timespec="seconds"), "piece": a.name, "prompt": piece["prompt"],
             "generation_id": gid, "tier": "Gen-2.5-High", "mode": "Raw 6000", "cost_estimate": 0.5, "balance_before": have}
    print("submitted", gid, flush=True)
    st = hyper3d(["poll", gid, "--timeout", "600"], timeout=700)
    if st.get("status") != "completed":
        entry["status"] = st.get("status")
        open(LOG, "a", encoding="utf-8").write(json.dumps(entry) + "\n")
        raise SystemExit("generation %s is %s; not retried." % (gid, st.get("status")))
    res = hyper3d(["result", gid])
    work = os.path.join(r"D:\t\gen\held", a.name)
    os.makedirs(work, exist_ok=True)
    for f in res.get("files", []):
        with urllib.request.urlopen(f["url"], timeout=300) as r, open(os.path.join(work, os.path.basename(f["name"])), "wb") as fh:
            shutil.copyfileobj(r, fh)
    entry.update({"status": "completed", "balance_after": balance(), "files": sorted(os.listdir(work))})
    open(LOG, "a", encoding="utf-8").write(json.dumps(entry) + "\n")
    print(json.dumps(entry))


if __name__ == "__main__":
    main()
