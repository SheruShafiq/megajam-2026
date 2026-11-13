"""A copy of Handoff/capture_in/gem_to_bvh.py (claude-capture) with one option added, --face-camera, for clips that
open in a bladed guard with no A-pose (claude-vidmo, 2026-11-13). To be folded back into the original by its owner.

One GEM-X motion result (video to motion, NVIDIA, on the SOMA skeleton) to a BVH on the 30-joint SOMA skeleton our
Kimodo clips use, so it takes the same road into the game: bvh_to_glb.py, ue_import_kimodo.py, retarget.py with the
Kimodo chain fixes (Handoff/anim/scripts/kimodo_to_vee.sh). Written during the jam (2026-11-13, claude-capture).

Run it with GEM-X's own environment (it needs py-soma-x and torch):

    D:/t/gemx/repo/.venv/Scripts/python.exe Handoff/capture_in/gem_to_bvh.py <motion.pt> --out <stem>
        [--soma-assets D:/t/gemx/repo/assets/soma] [--mirror] [--pin-root] [--start S --end S]

Writes <stem>.bvh (centimetres, Y up, the pelvis "Hips" as root, facing +Z, 30 fps) and <stem>.npz (the clip's joint
positions in the same frame, the camera's rotation, for pictures and checks).

The three faults of the Kimodo intake (DEVLOG, Nov 13) are guarded here:
- units: SOMA works in metres; everything is written in centimetres, as the BVH path reads it;
- the hips' rest height: the root's rest offset is the standing pelvis height above the floor, not zero;
- the rest pose: SOMA's bind pose (zero rotations) is a standing figure; every frame is written as the rotation
  relative to it, so the rest the retargeter lines up against is that figure. The script checks it stands and
  measures the written BVH against GEM-X's own joints (it stops if they disagree by more than 1 cm).
"""
import argparse
import importlib.util
import os
import sys

import numpy as np
import torch

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
_spec = importlib.util.spec_from_file_location("kimodo_gen", os.path.join(REPO, "AsCharged", "Scripts", "kimodo_gen.py"))
kg = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(kg)          # write_bvh, mat_to_quat: the Kimodo writer, so both BVHs are the same dialect

# Kimodo's skeleton (somaskel30), in its order: every name is a joint of GEM-X's 78
KEEP = ["Hips", "Spine1", "Spine2", "Chest", "Neck1", "Neck2", "Head", "Jaw", "LeftEye", "RightEye",
        "LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand", "LeftHandThumbEnd", "LeftHandMiddleEnd",
        "RightShoulder", "RightArm", "RightForeArm", "RightHand", "RightHandThumbEnd", "RightHandMiddleEnd",
        "LeftLeg", "LeftShin", "LeftFoot", "LeftToeBase", "RightLeg", "RightShin", "RightFoot", "RightToeBase"]
LEAVES = {"LeftHandThumbEnd", "LeftHandMiddleEnd", "RightHandThumbEnd", "RightHandMiddleEnd", "Jaw", "LeftEye", "RightEye"}
FEET = ["LeftFoot", "LeftToeBase", "RightFoot", "RightToeBase"]


def swap_side(n):
    return n.replace("Left", "#").replace("Right", "Left").replace("#", "Right")


def polar(m):
    """Nearest rotation to each 3x3 (the SOMA transforms may carry bone scale)."""
    u, _, vt = np.linalg.svd(m)
    r = u @ vt
    bad = np.linalg.det(r) < 0
    if np.any(bad):
        u[bad, :, -1] *= -1
        r = u @ vt
    return r


def aa_to_mat(aa):
    aa = np.asarray(aa, dtype=np.float64)
    th = np.linalg.norm(aa, axis=-1, keepdims=True)
    k = aa / np.maximum(th, 1e-12)
    K = np.zeros(aa.shape[:-1] + (3, 3))
    K[..., 0, 1], K[..., 0, 2], K[..., 1, 0] = -k[..., 2], k[..., 1], k[..., 2]
    K[..., 1, 2], K[..., 2, 0], K[..., 2, 1] = -k[..., 0], -k[..., 1], k[..., 0]
    th = th[..., None]
    return np.eye(3) + np.sin(th) * K + (1 - np.cos(th)) * (K @ K)


def yaw(deg):
    a = np.radians(deg)
    return np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]])


def soma_fk(motion, soma_assets):
    """World transforms (F, 78, 4, 4) of every frame and of the bind pose, joint names, parents."""
    from gem.common.soma.body import SomaFixedGs1BodyAdapter, SomaRuntimeConfig
    g = {k: v.cuda() for k, v in motion["pred_soma_params_global"].items()}
    ad = SomaFixedGs1BodyAdapter(SomaRuntimeConfig(data_root=soma_assets, device="cuda"))
    with torch.no_grad():
        out = ad(global_orient=g["global_orient"], body_pose=g["body_pose"], identity_coeffs=g["identity_coeffs"],
                 scale_params=g["scale_params"], transl=g["transl"], return_joints_only=True)
        T = out["transforms"][0].double().cpu().numpy()
        J = out["joints"][0].double().cpu().numpy()
        z = ad(global_orient=torch.zeros_like(g["global_orient"][:, :1]), body_pose=torch.zeros_like(g["body_pose"][:, :1]),
               identity_coeffs=g["identity_coeffs"][:, :1], scale_params=g["scale_params"][:, :1],
               transl=torch.zeros_like(g["transl"][:, :1]), return_joints_only=True)
        Tb = z["transforms"][0, 0].double().cpu().numpy()
    rt = ad.runtime
    names = list(rt.public_joint_names)
    par = np.asarray(torch.as_tensor(rt.output_joint_parent_ids).cpu()).astype(int)
    if len(names) != T.shape[1]:
        raise SystemExit("joint names (%d) and transforms (%d) disagree" % (len(names), T.shape[1]))
    # the transforms' translations are the public joints (Root is the extra first one)
    err = np.abs(T[:, 1:, :3, 3] - J).max()
    if err > 1e-3:
        raise SystemExit("transforms do not carry the joints' positions (%.4f m off)" % err)
    return T, Tb, names, par


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("motion")
    ap.add_argument("--out", required=True)
    ap.add_argument("--soma-assets", default="D:/t/gemx/repo/assets/soma")
    ap.add_argument("--mirror", action="store_true", help="flip left and right (the slate said 'mirror')")
    ap.add_argument("--pin-root", action="store_true", help="the hips keep their first frame's place on the floor")
    ap.add_argument("--start", type=float, help="seconds into the clip to keep from")
    ap.add_argument("--end", type=float, help="seconds into the clip to keep to")
    ap.add_argument("--rest-frames", type=int, default=10, help="frames at the start that face the phone (the A-pose)")
    ap.add_argument("--face-camera", action="store_true", help="the same as --face camera")
    ap.add_argument("--face", choices=["hips", "camera", "right", "left"], default="hips",
                    help="what the clip's forward is: where the hips point in the first frames (an A-pose), toward the "
                         "camera (a front-on clip that opens in a bladed guard), or toward the picture's right or left edge (a side-on clip)")
    a = ap.parse_args()

    motion = torch.load(a.motion, weights_only=False, map_location="cpu")
    fps = float(motion.get("sampling_fps", 30.0))
    T, Tb, names, par = soma_fk(motion, a.soma_assets)
    F = T.shape[0]
    idx = [names.index(n) for n in KEEP]
    kept = set(idx)

    def kept_parent(i):
        p = par[i]
        while p != i and p not in kept:
            if par[p] == p:
                return -1
            i, p = p, par[p]
        return -1 if p == i else KEEP.index(names[p])
    parents = [kept_parent(i) for i in idx]
    parents[0] = -1

    R = polar(T[:, idx, :3, :3])                     # (F, 30, 3, 3) world rotations
    P = T[:, idx][:, :, :3, 3].copy()                    # (F, 30, 3) world positions, metres
    Rb = polar(Tb[idx, :3, :3])
    Pb = Tb[idx, :3, 3].copy()
    k = {n: i for i, n in enumerate(KEEP)}

    # the bind pose must be a standing figure: head over hips over feet, feet on one level
    up = Pb[k["Head"], 1] - Pb[k["Hips"], 1]
    legs = Pb[k["Hips"], 1] - min(Pb[k[n], 1] for n in FEET)
    feet_level = abs(Pb[k["LeftFoot"], 1] - Pb[k["RightFoot"], 1])
    across_b = Pb[k["LeftLeg"]] - Pb[k["RightLeg"]]
    print("bind pose: head %.2f m above hips, hips %.2f m above the floor, feet level within %.3f m, left hip at x %+.2f"
          % (up, legs, feet_level, across_b[0]))
    if not (up > 0.3 and legs > 0.6 and feet_level < 0.03):
        raise SystemExit("SOMA's bind pose is not a standing figure here: do not write a rest from it")

    Wn = R @ np.swapaxes(Rb, -1, -2)[None]           # world rotation relative to the bind pose

    # camera to world (before the turn below): the hips' world and camera orientations differ by the camera alone
    Rg = aa_to_mat(motion["pred_soma_params_global"]["global_orient"][0].numpy())
    Rc = aa_to_mat(motion["pred_soma_params_incam"]["global_orient"][0].numpy())
    cam = Rg @ np.swapaxes(Rc, -1, -2)               # (F, 3, 3), camera axes (x right, y down, z ahead) in world
    cam = polar(cam.mean(0)[None])[0]                # one fixed camera

    # turn the clip so the opening A-pose faces +Z (the way the bind pose faces), hips over the origin
    n0 = max(1, min(a.rest_frames, F))
    across = (P[:n0, k["LeftLeg"]] - P[:n0, k["RightLeg"]]).mean(0)
    turn = np.degrees(np.arctan2(across[2], across[0]) - np.arctan2(across_b[2], across_b[0]))
    Ry = yaw(turn)
    across_t = Ry @ across
    if abs(np.degrees(np.arctan2(across_t[2], across_t[0]) - np.arctan2(across_b[2], across_b[0]))) > 0.5:
        Ry = yaw(-turn)
        turn = -turn
    face = "camera" if a.face_camera else a.face
    if face != "hips":
        fwd = {"camera": -cam[:, 2], "right": cam[:, 0], "left": -cam[:, 0]}[face]
        best = None
        for t in np.arange(-180.0, 180.0, 0.25):
            v = yaw(t) @ fwd
            s_ = np.arctan2(v[0], v[2])
            if best is None or abs(s_) < best[0]:
                best = (abs(s_), t)
        hips_turn = turn
        turn = best[1]
        Ry = yaw(turn)
        off = (hips_turn - turn + 180.0) % 360.0 - 180.0
        print("face %s: turned %.1f deg (her hips stand %.1f deg off that line in the first frames)" % (face, turn, off))
    Wn = Ry[None, None] @ Wn
    P = P @ Ry.T
    cam = Ry @ cam

    if a.mirror:
        S = np.diag([-1.0, 1.0, 1.0])
        sw = [k[swap_side(n)] for n in KEEP]
        sym = np.abs((Pb @ S)[sw] - Pb).max()
        if sym > 0.01:
            raise SystemExit("the bind pose is not symmetric (%.3f m): a mirror would bend the rest" % sym)
        Wn = S @ Wn[:, sw] @ S
        P = P[:, sw] @ S
        cam = S @ cam @ S

    # floor: most frames have a foot down; the lowest foot joint's 20th percentile is the floor
    lowest = P[:, [k[n] for n in FEET], 1].min(1)
    P[:, :, 1] -= np.percentile(lowest, 20)
    P[:, :, [0, 2]] -= P[0, k["Hips"], [0, 2]]

    f0 = int(round(a.start * fps)) if a.start is not None else 0
    f1 = min(F, int(round(a.end * fps)) + 1) if a.end is not None else F
    Wn, P = Wn[f0:f1], P[f0:f1].copy()
    P[:, :, [0, 2]] -= P[0, k["Hips"], [0, 2]]
    if a.pin_root:
        P[:, :, [0, 2]] -= P[:, k["Hips"], None][:, :, [0, 2]]
    Fk = P.shape[0]

    # BVH: offsets from the bind pose (world axes, since the rest rotations are now identity), local = parent^T child
    offsets = np.array([[0.0, 0.0, 0.0] if p < 0 else Pb[j] - Pb[p] for j, p in enumerate(parents)])
    offsets[0] = [0.0, legs, 0.0]                    # the hips' rest height above the floor (Kimodo fault 2)
    L = np.array([Wn[:, j] if p < 0 else np.swapaxes(Wn[:, p], -1, -2) @ Wn[:, j] for j, p in enumerate(parents)])
    rots = kg.mat_to_quat(L)                         # (30, F, 4) xyzw
    root_pos = P[:, 0].copy()
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    kg.write_bvh(a.out + ".bvh", KEEP, parents, offsets * 100.0, root_pos * 100.0, rots, int(round(fps)))

    # check: the BVH's own forward kinematics against GEM-X's joints (relative to the hips; leaves skip the fingers)
    fk = np.zeros_like(P)
    Wf = np.zeros((len(KEEP), Fk, 3, 3))
    for j, p in enumerate(parents):
        if p < 0:
            Wf[j], fk[:, j] = L[j], root_pos
        else:
            Wf[j] = Wf[p] @ L[j]
            fk[:, j] = fk[:, p] + (Wf[p] @ offsets[j])
    d = np.linalg.norm((fk - fk[:, :1]) - (P - P[:, :1]), axis=-1) * 100
    body = [j for j, n in enumerate(KEEP) if n not in LEAVES]
    print("frames %d at %d fps, turned %.1f deg, mirror %s, pin root %s" % (Fk, fps, turn, a.mirror, a.pin_root))
    print("BVH against GEM-X joints: body worst %.3f cm, hand/face leaves worst %.2f cm"
          % (d[:, body].max(), d.max()))
    if d[:, body].max() > 1.0:
        raise SystemExit("the BVH does not reproduce GEM-X's joints: not written as good")
    np.savez(a.out + ".npz", names=np.array(KEEP), parents=np.array(parents), positions=P * 100.0, fps=fps,
             camera=cam, frame_start=f0, source=str(motion.get("video", {}).get("source", {}).get("path", "")),
             source_start=float(motion.get("video", {}).get("source", {}).get("requested_start", 0.0)))
    print("wrote", a.out + ".bvh")


if __name__ == "__main__":
    main()
