"""Build timed animation clips from the game's pose set: real in-betweens, not snaps.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/anim/scripts/make_moves.py --moves Handoff/anim/moves.json --body accused [--only Heavy,Cut]

Every frame (30 fps) is solved by posekit from targets blended between the key poses, so feet that stand
still in two keys stand still in every frame between them, and hands travel in arcs set by the poses.
Keys are timed and eased per moves.json; a blow gets a short accelerating fall and a follow-through past
the strike before it settles. Each clip is written to /Game/Anim/<Body>/A_<Move> through
tools/pose/ue_write_anim.py, with a sync marker "Blow" where the blow lands.

Reads AsCharged/Poses/fighter.json and AsCharged/Scripts/bake_poses.py (resolve, body table) and edits
neither. Written during the jam (2026-11-12).
"""
import argparse
import copy
import json
import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
sys.path.insert(0, os.path.join(REPO, "tools", "pose"))
sys.path.insert(0, os.path.join(REPO, "AsCharged", "Scripts"))
import bake_poses  # noqa: E402
import posekit  # noqa: E402
import uemcp  # noqa: E402

VECTORS = ("pole", "aim", "palm", "blade", "fingers")
SCALARS = ("pitch", "yaw", "roll", "shrug")


def ease(kind, u):
    if kind == "in":
        return u * u * u
    if kind == "out":
        return 1 - (1 - u) ** 3
    if kind == "inout":
        return u * u * (3 - 2 * u)
    return u


def lerp(a, b, t):
    return a + (b - a) * t


def blend_part(a, b, t):
    """Blend two part dicts (hips, hand_r, ...). t may be above 1 (follow-through)."""
    if a is None:
        return copy.deepcopy(b)
    if b is None:
        return copy.deepcopy(a)
    out = {}
    for key in set(a) | set(b):
        va, vb = a.get(key), b.get(key)
        if key == "pos":
            va = va if va is not None else vb
            vb = vb if vb is not None else va
            out[key] = [lerp(x, y, t) for x, y in zip(va, vb)]
        elif key in SCALARS:
            default = 0.15 if key == "shrug" else 0.0
            out[key] = lerp(va if va is not None else default, vb if vb is not None else default, t)
        elif key in VECTORS:
            if va is None or vb is None:
                out[key] = list(va if va is not None else vb)
            else:
                v = [lerp(x, y, t) for x, y in zip(va, vb)]
                n = math.sqrt(sum(c * c for c in v)) or 1.0
                out[key] = [c / n for c in v]
        else:
            out[key] = copy.deepcopy(vb if t >= 0.5 else va)
    # A hand oriented by "blade" in one pose and by "aim" in the other: keep one mode, the nearer key's.
    if "blade" in out and "aim" in out:
        drop = "aim" if ("blade" in (b if t >= 0.5 else a)) else "blade"
        out.pop(drop, None)
        if drop == "aim":
            out.pop("palm", None)
    return out


def blend(sa, sb, t):
    out = {}
    for part in set(sa) | set(sb):
        pa, pb = sa.get(part), sb.get(part)
        if isinstance(pa, dict) or isinstance(pb, dict):
            out[part] = blend_part(pa, pb, t)
        else:
            out[part] = pb if t >= 0.5 else pa   # finger presets: nearer key
    return out


def add(spec, extra):
    out = copy.deepcopy(spec)
    for part, values in extra.items():
        p = out.setdefault(part, {})
        for key, value in values.items():
            if key == "pos":
                p["pos"] = [x + y for x, y in zip(p.get("pos", [0, 0, 0]), value)]
            else:
                p[key] = p.get(key, 0.0) + value
    return out


def key_spec(specs, pose):
    if isinstance(pose, str):
        return specs[pose]
    if "over" in pose:
        a, b, t = pose["over"]
        return blend(specs[a], specs[b], t)
    return add(specs[pose["pose"]], pose.get("add", {}))


def sample(specs, move, fps):
    keys = [(k[0], key_spec(specs, k[1]), k[2]) for k in move["keys"]]
    end = keys[-1][0]
    count = int(round(end * fps)) + 1
    frames = []
    for f in range(count):
        t = min(f / fps, end)
        i = max(i for i, k in enumerate(keys) if k[0] <= t + 1e-9)
        if i == len(keys) - 1:
            frames.append(keys[i][1])
            continue
        (t0, s0, _), (t1, s1, kind) = keys[i], keys[i + 1]
        frames.append(blend(s0, s1, ease(kind, (t - t0) / (t1 - t0))))
    return frames


MARKER = """
import unreal
anim = unreal.load_asset(ARGS["anim"])
unreal.AnimationLibrary.remove_all_animation_sync_markers(anim)
for name, at in ARGS["markers"]:
    if not unreal.AnimationLibrary.is_valid_anim_notify_track_name(anim, "Marks"):
        unreal.AnimationLibrary.add_animation_notify_track(anim, "Marks")
    unreal.AnimationLibrary.add_animation_sync_marker(anim, name, at, "Marks")
anim.set_editor_property("enable_root_motion", False)
unreal.EditorAssetLibrary.save_loaded_asset(anim)
[str(m.marker_name) for m in anim.get_editor_property("authored_sync_markers")]
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--moves", required=True)
    ap.add_argument("--body", default="accused", choices=sorted(bake_poses.BODIES))
    ap.add_argument("--only")
    a = ap.parse_args()
    job = json.load(open(a.moves, encoding="utf-8-sig"))
    fps = job.get("fps", 30)
    poses = json.load(open(os.path.join(REPO, "AsCharged", "Poses", "fighter.json"), encoding="utf-8"))
    specs = bake_poses.resolve(poses["poses"])
    body = bake_poses.BODIES[a.body]
    skeleton = posekit.Skeleton.load(os.path.join(REPO, body["skeleton"]))
    reference = posekit.Skeleton.load(os.path.join(REPO, bake_poses.BODIES["accused"]["skeleton"]))
    scale = skeleton.gpos_of(skeleton.map.pelvis)[2] / reference.gpos_of(reference.map.pelvis)[2]
    for spec in specs.values():   # the same per-body scaling bake_poses.py uses
        for part in spec.values():
            if isinstance(part, dict) and "pos" in part:
                part["pos"] = [v * scale for v in part["pos"]]
    client = uemcp.Client(timeout=600)
    marker_script = os.path.join(os.environ.get("TEMP", "."), "anim_markers.py")
    with open(marker_script, "w", encoding="utf-8") as fh:
        fh.write(MARKER)

    def call(fn, *args):
        for _ in range(60):
            try:
                return fn(*args)
            except RuntimeError as e:
                if "slow task" not in str(e):
                    raise
                time.sleep(10)
        raise RuntimeError("editor stayed busy")

    folder = "/Game/Anim/" + a.body.capitalize()
    for name, move in job["moves"].items():
        if a.only and name not in a.only.split(","):
            continue
        frames = sample(specs, move, fps)
        notes = set()
        solved = []
        for spec in frames:
            pose = posekit.solve(skeleton, spec)
            notes.update(pose.notes)
            solved.append(pose)
        bones = {b: {"pos": [list(p.local_pos[i]) for p in solved], "rot": [list(p.local_rot[i]) for p in solved]}
                 for i, b in enumerate(skeleton.names)}
        written = call(client.python, os.path.join(REPO, "tools", "pose", "ue_write_anim.py"),
                       {"mesh": body["mesh"], "folder": folder, "name": "A_" + name, "fps": fps, "bones": bones, "save": True})
        made = "-"   # the runtime reads t_land / t_raised from NOTES.md; no markers needed
        print("%-12s %3d frames (%.2f s)%s  markers %s  %s" % (name, len(solved), (len(solved) - 1) / fps,
              "  blow at %.2f s" % move["blow"] if "blow" in move else "", made,
              ("solver notes: " + "; ".join(sorted(notes))[:200]) if notes else ""))


if __name__ == "__main__":
    main()

