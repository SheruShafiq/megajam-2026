"""Measure a body's joints in play, as the player sees them (clips, blends, finger curls and hand placement together),
and flag anything a human joint cannot do. Asked for by the human (Nov 13): no finger bent backwards past straight,
no wrist past about 80 degrees, no elbow or knee bending backwards, no thumb turned through the palm.

  python Handoff/anim/scripts/joint_limits.py --tag Wife --console "ac.Beat 11" [--console ...] --seconds 6
         [--settle 3] [--slomo 0.4] --out <file.json>

Starts play in the editor, samples the tagged body's bones (world positions and rotations) as often as it can, then
reports per joint the worst value and every flagged sample. Which way is "toward the palm" is calibrated once per hand
(--calibrate on a closed fist: Axon's pistol hand and resting hand, checked by eye in close-ups on Nov 13) and kept in
joint_limits_palm.json. An elbow and a knee must keep bending the way they bend in the first sample where they are
bent more than 30 degrees. Written during the jam (2026-11-13, claude-anim).
"""
import argparse
import json
import math
import os
import sys
import time

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

FINGERS = ("index", "middle", "ring", "pinky")
BONES = ["upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "hand_l", "hand_r", "thigh_l", "thigh_r", "calf_l",
         "calf_r", "foot_l", "foot_r"] + ["%s_%02d_%s" % (f, k, s) for f in FINGERS + ("thumb",) for k in (1, 2, 3) for s in "lr"]
GRAB = r'''
import unreal, json
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
out = {}
if w:
    found = list(unreal.GameplayStatics.get_all_actors_with_tag(w, ARGS["tag"]))
    if ARGS["tag"] == "player":   # the player's body has no tag
        found = [unreal.GameplayStatics.get_player_pawn(w, 0)]
    for a in found:
        m = a.get_component_by_class(unreal.SkeletalMeshComponent)
        for b in ARGS["bones"]:
            t = m.get_socket_transform(b, unreal.RelativeTransformSpace.RTS_WORLD)
            q = t.rotation
            out[b] = [t.translation.x, t.translation.y, t.translation.z, q.x, q.y, q.z, q.w]
        out["_t"] = unreal.GameplayStatics.get_time_seconds(w)
        break
json.dumps(out)
'''


def ang(u, v):
    u, v = u / (np.linalg.norm(u) + 1e-9), v / (np.linalg.norm(v) + 1e-9)
    return math.degrees(math.acos(max(-1.0, min(1.0, float(u @ v)))))


def qrot(q, v):
    x, y, z, w = q
    u = np.array([x, y, z])
    return 2 * (u @ v) * u + (w * w - u @ u) * v + 2 * w * np.cross(u, v)


def qinv(q):
    return np.array([-q[0], -q[1], -q[2], q[3]])


def seg_gap(p1, q1, p2, q2):
    """Closest distance between two segments (cm)."""
    d1, d2, r = q1 - p1, q2 - p2, p1 - p2
    a, e, f = d1 @ d1, d2 @ d2, d2 @ r
    c, b = d1 @ r, d1 @ d2
    den = a * e - b * b
    s = np.clip((b * f - c * e) / den, 0, 1) if den > 1e-9 else 0.0
    t = np.clip((b * s + f) / e, 0, 1)
    s = np.clip((b * t - c) / a, 0, 1)
    return float(np.linalg.norm((p1 + d1 * s) - (p2 + d2 * t)))


def arm_gap(s):
    """The two arms' closest approach (cm): upper arm, forearm and hand of each against the other's. Under about 7 cm
    the sleeves meet, under 0 they pass through (the human, Nov 13: "her arms cross through each other")."""
    P = lambda b: np.array(s[b][:3])
    seg = lambda side: [(P("upperarm_" + side), P("lowerarm_" + side)), (P("lowerarm_" + side), P("hand_" + side)),
                        (P("hand_" + side), P("middle_03_" + side))]
    return min(seg_gap(a, b, c, d) for a, b in seg("l") for c, d in seg("r"))


def analyse(samples, finger_sign):
    P = lambda s, b: np.array(s[b][:3])
    Q = lambda s, b: np.array(s[b][3:])
    worst, flags, ref = {}, [], {}

    def note(key, val, t, bad, what):
        if key not in worst or val > worst[key][0]:
            worst[key] = (round(val, 1), round(t, 2))
        if bad:
            flags.append({"t": round(t, 2), "joint": key, "value": round(val, 1), "what": what})

    for s in samples:
        t = s["_t"]
        g = arm_gap(s)
        note("arms_gap_min", -g, t, g < 7.0, "arms %.1f cm apart (sleeves meet or pass through)" % g)
        for side in "lr":
            S, E, W, H = P(s, "upperarm_" + side), P(s, "lowerarm_" + side), P(s, "hand_" + side), P(s, "middle_01_" + side)
            bend = ang(E - S, W - E)
            n = qrot(qinv(Q(s, "upperarm_" + side)), np.cross(E - S, W - E))
            key = "elbow_" + side
            if key not in ref and bend > 30:
                ref[key] = n / np.linalg.norm(n)
            note(key, bend, t, key in ref and bend > 10 and float(n @ ref[key]) < 0, "elbow bends backwards %.0f deg" % bend)
            wrist = ang(W - E, H - W)
            note("wrist_" + side, wrist, t, wrist > 80, "wrist %.0f deg" % wrist)
            Fo, K, A = P(s, "thigh_" + side), P(s, "calf_" + side), P(s, "foot_" + side)
            kb = ang(K - Fo, A - K)
            kn = qrot(qinv(Q(s, "thigh_" + side)), np.cross(K - Fo, A - K))
            key = "knee_" + side
            if key not in ref and kb > 30:
                ref[key] = kn / np.linalg.norm(kn)
            note(key, kb, t, key in ref and kb > 10 and float(kn @ ref[key]) < 0, "knee bends backwards %.0f deg" % kb)
            N = np.cross(H - W, P(s, "index_01_" + side) - P(s, "pinky_01_" + side))
            N = N / (np.linalg.norm(N) + 1e-9) * finger_sign[side]          # toward the palm
            for f in FINGERS:
                p1, p2, p3 = P(s, "%s_01_%s" % (f, side)), P(s, "%s_02_%s" % (f, side)), P(s, "%s_03_%s" % (f, side))
                # the last segment: the middle bone's own axis carried on by the last bone's turn
                axis2 = qrot(qinv(Q(s, "%s_02_%s" % (f, side))), p3 - p2)
                tip = qrot(Q(s, "%s_03_%s" % (f, side)), axis2)
                # which way round the knuckles' hinge (index to pinky) carries a finger toward the palm; a bend is
                # signed by its own turn about that hinge, which holds however far the finger has already curled
                X = P(s, "index_01_" + side) - P(s, "pinky_01_" + side)
                X = X / (np.linalg.norm(X) + 1e-9)
                palmward = 1 if float(np.cross(H - W, N) @ X) >= 0 else -1
                for j, (a, b) in enumerate(((H - W, p2 - p1), (p2 - p1, p3 - p2), (p3 - p2, tip))):
                    signed = ang(a, b) * (1 if float(np.cross(a, b) @ X) * palmward >= 0 else -1)   # + toward the palm
                    key = "%s%d_%s" % (f, j + 1, side)
                    note(key, -signed, t, signed < -15, "%s joint %d bent backwards %.0f deg past straight" % (f, j + 1, -signed))
            d = float((P(s, "thumb_03_" + side) - W) @ N)
            note("thumb_" + side, -d, t, d < -3.0, "thumb tip %.1f cm behind the back of the hand" % -d)
    return worst, flags


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True)
    ap.add_argument("--console", action="append", default=[])
    ap.add_argument("--pre", action="append", default=[], help="console command run before play starts")
    ap.add_argument("--seconds", type=float, default=5.0)
    ap.add_argument("--settle", type=float, default=3.0)
    ap.add_argument("--slomo", type=float, default=0.4)
    ap.add_argument("--calibrate", action="store_true", help="print the palm sign per hand from this run (a fist)")
    ap.add_argument("--out", required=True)
    ap.add_argument("--reuse", action="store_true", help="analyse <out>.samples.json again, without playing")
    a = ap.parse_args()
    if a.reuse:
        samples = json.load(open(a.out + ".samples.json"))
        worst, flags = analyse(samples, json.load(open(os.path.join(HERE, "joint_limits_palm.json"))))
        json.dump({"tag": a.tag, "samples": len(samples), "worst": worst, "flags": flags}, open(a.out, "w"), indent=1)
        print(json.dumps({"samples": len(samples), "flags": len(flags), "first_flags": flags[:8]}))
        return
    c = uemcp.Client(timeout=120)
    for cmd in a.pre:   # read when play starts
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": cmd})
    c.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(4)
    for cmd in a.console:
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": cmd})
    time.sleep(a.settle)
    c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale %g" % a.slomo})
    tmp = os.path.join(os.environ.get("TEMP", HERE), "joint_grab_%d.py" % os.getpid())
    open(tmp, "w").write(GRAB)
    samples, first = [], None
    try:
        for _ in range(2000):
            try:
                r = c.python(tmp, {"tag": a.tag, "bones": BONES})
            except RuntimeError as e:   # the editor preparing clips after a restart blocks its tools for a while
                if "slow task" not in str(e):
                    raise
                time.sleep(2)
                continue
            s = r if isinstance(r, dict) else json.loads(r)
            if "_t" not in s:
                continue
            first = s["_t"] if first is None else first
            samples.append(s)
            if s["_t"] - first >= a.seconds:
                break
    finally:
        os.remove(tmp)
        c.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.TimeScale 1"})
        c.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    for s in samples:
        s["_t"] -= first
    json.dump(samples, open(a.out + ".samples.json", "w"))
    if a.calibrate:
        s = samples[len(samples) // 2]
        P = lambda b: np.array(s[b][:3])
        for side in "lr":
            N = np.cross(P("middle_01_" + side) - P("hand_" + side), P("index_01_" + side) - P("pinky_01_" + side))
            curl = sum(float((P("%s_03_%s" % (f, side)) - P("%s_01_%s" % (f, side))) @ N) for f in FINGERS)   # fingertips of a fist
            thumb = float((P("thumb_03_" + side) - P("hand_" + side)) @ N)
            print("palm sign", side, 1 if curl > 0 else -1, "(thumb on the same side: %s)" % ((curl > 0) == (thumb > 0)))
        return
    sign = json.load(open(os.path.join(HERE, "joint_limits_palm.json")))
    worst, flags = analyse(samples, sign)
    rep = {"tag": a.tag, "console": a.console, "samples": len(samples), "seconds": a.seconds, "worst": worst, "flags": flags}
    json.dump(rep, open(a.out, "w"), indent=1)
    print(json.dumps({"samples": len(samples), "flags": len(flags), "first_flags": flags[:8]}))


if __name__ == "__main__":
    main()
