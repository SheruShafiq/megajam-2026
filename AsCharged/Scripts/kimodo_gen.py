"""Generate a motion clip from text with NVIDIA's Kimodo (shipped with UE 5.9 as the Kimodo plugin), outside the
editor, and write it as a BVH for the existing path into the game (Handoff/anim/scripts/bvh_to_glb.py, import,
retarget.py onto a game body). Written during the jam (2026-11-13).

Run it with the Python environment the editor made for the plugin's requirements (torch with CUDA and the rest):

    D:/t/FxProbe/Intermediate/PipInstall/Scripts/python.exe AsCharged/Scripts/kimodo_gen.py
        --text "An old judge raises a gavel and strikes it down once on the bench" --seconds 3 --out D:/t/gen/kimodo/strike
        [--seed 7] [--variations 1] [--steps 100]

Needs a Hugging Face login with access to meta-llama/Meta-Llama-3-8B-Instruct (Kimodo's text encoder is built on it;
the human accepts that licence and logs in with `hf auth login`; the token never passes through here). First run
downloads the weights (about 16 GB) into the Hugging Face cache. Output: <out>.bvh (centimetres, Y up, the SOMA skeleton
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


def qmat(q):
    x, y, z, w = q[..., 0], q[..., 1], q[..., 2], q[..., 3]
    return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], -1),
                     np.stack([2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], -1),
                     np.stack([2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], -1)], -2)


def mat_to_quat(m):
    """(..., 3, 3) rotation matrices to xyzw quaternions."""
    m = np.asarray(m, dtype=np.float64)
    t = m[..., 0, 0] + m[..., 1, 1] + m[..., 2, 2]
    q = np.empty(m.shape[:-2] + (4,))
    w = np.sqrt(np.maximum(0.0, 1 + t)) / 2
    x = np.sqrt(np.maximum(0.0, 1 + m[..., 0, 0] - m[..., 1, 1] - m[..., 2, 2])) / 2
    y = np.sqrt(np.maximum(0.0, 1 - m[..., 0, 0] + m[..., 1, 1] - m[..., 2, 2])) / 2
    z = np.sqrt(np.maximum(0.0, 1 - m[..., 0, 0] - m[..., 1, 1] + m[..., 2, 2])) / 2
    q[..., 0] = np.copysign(x, m[..., 2, 1] - m[..., 1, 2])
    q[..., 1] = np.copysign(y, m[..., 0, 2] - m[..., 2, 0])
    q[..., 2] = np.copysign(z, m[..., 1, 0] - m[..., 0, 1])
    q[..., 3] = w
    return q / np.linalg.norm(q, axis=-1, keepdims=True)


REST = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "SourceArt", "Anim", "kimodo_rest_standing.npz")


def rest_on_first_frame(parents, offsets, rots, rest=None):
    """Kimodo's rest (identity rotations) is not a standing figure: its bone offsets point every which way and
    only the rotations make a person. A retargeter lines the target body up against the source's rest, so with
    that rest the judge's legs were twisted (Nov 13). Re-express the clip with the first frame as the rest:
    new offsets are the first frame's bone vectors in world space, new rest rotations are identity, and each
    frame's rotations become W'(f) = W(f) W(0)^-1, made local again. The motion itself is unchanged.
    rest: local rotations (J, 4) of a pose to use as the rest instead of the first frame. Every clip uses the same
    standing pose (REST, the first frame of the first gavel strike): a seated clip's own first frame made "seated"
    the rest, and the retargeter would have stood the judge up at chair height."""
    J, F = rots.shape[0], rots.shape[1]
    L = qmat(rots)                                   # (J, F, 3, 3) local
    W = np.zeros_like(L)
    order = []
    seen = set()
    while len(order) < J:                            # parents before children
        for j in range(J):
            if j not in seen and (parents[j] < 0 or parents[j] in seen):
                order.append(j)
                seen.add(j)
    for j in order:
        W[j] = L[j] if parents[j] < 0 else W[parents[j]] @ L[j]
    if rest is None:
        W0 = W[:, 0]
    else:
        Lr = qmat(np.asarray(rest))
        W0 = np.zeros_like(Lr)
        for j in order:
            W0[j] = Lr[j] if parents[j] < 0 else W0[parents[j]] @ Lr[j]
    new_off = np.array([offsets[j] if parents[j] < 0 else W0[parents[j]] @ offsets[j] for j in range(J)])
    Wn = W @ np.linalg.inv(W0)[:, None]              # world rotation relative to the rest pose
    Ln = np.array([Wn[j] if parents[j] < 0 else np.swapaxes(Wn[parents[j]], -1, -2) @ Wn[j] for j in range(J)])
    return new_off, mat_to_quat(Ln)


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
    ap.add_argument("--cfg-text", type=float, default=2.0, help="how hard the motion follows the words (plugin 0-5)")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    os.makedirs(os.path.dirname(a.out), exist_ok=True)

    import kimodo_generate as kg
    frames = int(round(a.seconds * a.fps))
    t0 = time.time()
    res = kg.infer_only({"description": a.text, "num_frames": frames, "frame_rate": a.fps, "random_seed": a.seed,
                         "num_variations": a.variations, "use_trajectory": False, "diffusion_steps": a.steps,
                         "post_processing": a.post, "cfg_text_weight": a.cfg_text},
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
        # The root's rest offset carries the standing pelvis height (frame 0), as Meshy's BVH does: with the hips
        # resting on the floor the retargeter scaled root motion by target/source pelvis height (about 100 to 0)
        # and threw the judge 100 m into the air (Nov 13).
        # (the standing rest's own height, the same for every clip: a seated clip's 53 cm would have doubled its hips)
        offsets[pelvis - 1] = [0.0, float(np.load(REST)["hips_height"]), 0.0]
        stem = "%s_v%d" % (a.out, v)
        offsets, rots_v = rest_on_first_frame(parents, offsets, rot[v, 1:], np.load(REST)["rotations"][1:])
        # centimetres: the BVH path into the game (bvh_to_glb.py, bvh_sheet.py) reads BVH as centimetres, as Meshy writes it
        write_bvh(stem + ".bvh", jn, parents, offsets * 100.0, root_pos * 100.0, rots_v, int(res["frame_rate"]))
        np.savez(stem + ".npz", names=np.array(names), positions=pos[v], rotations=rot[v],
                 parents=np.array(sk_parents), fps=res["frame_rate"], text=a.text)
        print("wrote", stem + ".bvh")


if __name__ == "__main__":
    main()
