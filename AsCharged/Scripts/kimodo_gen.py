"""Generate a motion clip from text with NVIDIA's Kimodo (shipped with UE 5.9 as the Kimodo plugin), outside the
editor, and write it as a BVH for the existing path into the game (Handoff/anim/scripts/bvh_to_glb.py, import,
retarget.py onto a game body). Written during the jam (2026-11-13).

Run it with the Python environment the editor made for the plugin's requirements (torch with CUDA and the rest):

    D:/t/FxProbe/Intermediate/PipInstall/Scripts/python.exe AsCharged/Scripts/kimodo_gen.py
        --text "An old judge raises a gavel and strikes it down once on the bench" --seconds 3 --out D:/t/gen/kimodo/strike
        [--seed 7] [--variations 1] [--steps 100]

Needs a Hugging Face login with access to meta-llama/Meta-Llama-3-8B-Instruct (Kimodo's text encoder is built on it;
the human accepts that licence and logs in with `hf auth login`; the token never passes through here). First run
downloads the weights (about 16 GB) into the Hugging Face cache. Output: <out>.bvh (metres, Y up, the SOMA skeleton
with the pelvis as root) and <out>.npz (the raw arrays), one pair per variation (_v0, _v1, ...).
"""
import argparse
import os
import sys
import time

import numpy as np

KIMODO = r"C:\Program Files\Epic Games\UE_5.9\Engine\Plugins\Experimental\Animation\Kimodo\Content\Python\kimodo"
sys.path.insert(0, KIMODO)


def quat_to_zxy_degrees(q):
    """xyzw quaternions (N, 4) to BVH Euler angles for the channel order Zrotation Xrotation Yrotation
    (R = Rz Rx Ry), in degrees, returned as (z, x, y) columns."""
    x, y, z, w = q[:, 0], q[:, 1], q[:, 2], q[:, 3]
    # rotation matrix entries needed for the ZXY decomposition
    r01 = 2 * (x * y - z * w)
    r11 = 1 - 2 * (x * x + z * z)
    r21 = 2 * (y * z + x * w)
    r20 = 2 * (x * z - y * w)
    r22 = 1 - 2 * (x * x + y * y)
    ax = np.arcsin(np.clip(r21, -1.0, 1.0))
    az = np.arctan2(-r01, r11)
    ay = np.arctan2(-r20, r22)
    return np.degrees(np.stack([az, ax, ay], 1))


def write_bvh(path, names, parents, offsets, root_pos, rots, fps):
    """names/parents/offsets for the joints (parents[-1] for the root), root_pos (F, 3), rots (J, F, 4) xyzw."""
    children = {i: [] for i in range(len(names))}
    for i, p in enumerate(parents):
        if p >= 0:
            children[p].append(i)
    order = []
    lines = ["HIERARCHY"]

    def emit(i, depth):
        pad = "  " * depth
        order.append(i)
        kind = "ROOT" if parents[i] < 0 else "JOINT"
        lines.append("%s%s %s" % (pad, kind, names[i]))
        lines.append(pad + "{")
        o = offsets[i]
        lines.append("%s  OFFSET %.6f %.6f %.6f" % (pad, o[0], o[1], o[2]))
        if parents[i] < 0:
            lines.append(pad + "  CHANNELS 6 Xposition Yposition Zposition Zrotation Xrotation Yrotation")
        else:
            lines.append(pad + "  CHANNELS 3 Zrotation Xrotation Yrotation")
        for c in children[i]:
            emit(c, depth + 1)
        if not children[i]:
            lines.append(pad + "  End Site")
            lines.append(pad + "  {")
            lines.append(pad + "    OFFSET 0.0 0.02 0.0")
            lines.append(pad + "  }")
        lines.append(pad + "}")

    emit(int(np.where(np.asarray(parents) < 0)[0][0]), 0)
    frames = root_pos.shape[0]
    eul = [quat_to_zxy_degrees(rots[j]) for j in range(len(names))]
    lines += ["MOTION", "Frames: %d" % frames, "Frame Time: %.6f" % (1.0 / fps)]
    for f in range(frames):
        row = ["%.6f %.6f %.6f" % tuple(root_pos[f])]
        for j in order:
            row.append("%.4f %.4f %.4f" % tuple(eul[j][f]))
        lines.append(" ".join(row))
    with open(path, "w", encoding="utf8") as h:
        h.write("\n".join(lines) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--text", required=True)
    ap.add_argument("--seconds", type=float, default=3.0)
    ap.add_argument("--fps", type=int, default=30)
    ap.add_argument("--seed", type=int, default=7)
    ap.add_argument("--variations", type=int, default=1)
    ap.add_argument("--steps", type=int, default=100)
    # The plugin's foot-contact clean-up is done by the editor's C++ (a file service the worker talks to): it is
    # not there outside the editor, so it is off here. Fine for motion with planted feet; watch for foot slide.
    ap.add_argument("--post", action="store_true")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    os.makedirs(os.path.dirname(a.out), exist_ok=True)

    import kimodo_generate as kg
    frames = int(round(a.seconds * a.fps))
    t0 = time.time()
    res = kg.infer_only({"description": a.text, "num_frames": frames, "frame_rate": a.fps, "random_seed": a.seed,
                         "num_variations": a.variations, "use_trajectory": False, "diffusion_steps": a.steps,
                         "post_processing": a.post},
                        progress_cb=None, status_detail_cb=lambda s: s and print("[status]", s, flush=True))
    if res.get("result_code") != 0:
        sys.exit("Kimodo failed (%s): %s" % (res.get("result_code"), res.get("error_message")))
    print("generated in %.1f s" % (time.time() - t0))
    model = kg._get_persistent_state().model_cache[0]
    sk = model.skeleton
    names = list(res["bone_names"])                  # "root" (a floor bone the plugin adds) + the skeleton's own
    nb, nf, nv = len(names), int(res["num_frames"]), int(res["num_variations"])
    pos = np.asarray(res["position_values"]).reshape(nv, nb, nf, 3)
    rot = np.asarray(res["rotation_values"]).reshape(nv, nb, nf, 4)
    sk_parents = sk.joint_parents.detach().cpu().numpy().astype(int)
    pelvis = 1 + int(sk.root_idx)
    for v in range(nv):
        # Drop the synthetic floor bone: the pelvis becomes the BVH root carrying the whole root motion
        # (floor x/z from "root", height from the pelvis's own track).
        jn = names[1:]
        parents = [(p if p != i else -1) for i, p in enumerate(sk_parents)]
        offsets = pos[v, 1:, 0, :].copy()
        root_pos = pos[v, 0].copy()
        root_pos[:, 1] = pos[v, pelvis, :, 1]
        offsets[pelvis - 1] = 0.0
        stem = "%s_v%d" % (a.out, v)
        write_bvh(stem + ".bvh", jn, parents, offsets, root_pos, rot[v, 1:], int(res["frame_rate"]))
        np.savez(stem + ".npz", names=np.array(names), positions=pos[v], rotations=rot[v],
                 parents=np.array(sk_parents), fps=res["frame_rate"], text=a.text)
        print("wrote", stem + ".bvh")


if __name__ == "__main__":
    main()
