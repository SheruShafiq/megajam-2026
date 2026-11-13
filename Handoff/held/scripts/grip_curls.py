"""Finger-curl poses per body, object and hand, solved offline with the game's own solver (tools/pose/posekit.py).

  python Handoff/held/scripts/grip_curls.py [judgev2 ...]   -> Handoff/held/grip_curls.json

Bodies named on the command line are solved and merged into the file; others in it (and objects added to it by other
scripts, such as the knife's curls) are kept. With no names, the original four bodies.

For each body (accused, wife, brother, faceless), object (Sword, SheathedSword, Pistol, Gavel) and hand (r, l):
the local rotations of the 15 finger and thumb bones, closed around that object's handle. How far each finger
closes follows the handle's thickness (a thin gavel handle closes the hand further than a scabbard); on the pistol
the index finger stays straighter, along the frame, off the trigger. The JSON is what ue_write_grips.py (run in
the editor after the quiet window) writes as one-frame AnimSequences /Game/Anim/<Body>/A_Grip_<Object>_<R|L>
holding finger bones only, for the lead to layer over the finger bones. Written during the jam (2026-11-12).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools", "pose"))
import posekit  # noqa: E402

# Handle thickness (cm, from AsCharged/Scripts/blender/make_props.py) and the curl it takes (posekit's 0..1 scale:
# 0.8 is its "grip", 1.0 its "fist").
OBJECTS = {
    "Sword": {"handle_cm": 3.2, "curl": 0.86, "index": None},
    "SheathedSword": {"handle_cm": 4.2, "curl": 0.74, "index": None},
    "Pistol": {"handle_cm": 3.2, "curl": 0.86, "index": 0.30},
    "Gavel": {"handle_cm": 2.2, "curl": 0.95, "index": None},
}


def finger_bones(sk, side):
    m = sk.map
    return [b for finger in getattr(m, "fingers_" + side) for b in finger] + list(getattr(m, "thumb_" + side))


def main():
    path = os.path.join(REPO, "Handoff", "held", "grip_curls.json")
    old = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {"objects": {}, "poses": {}}
    out = old["poses"]
    for body in sys.argv[1:] or ("accused", "wife", "brother", "faceless"):
        out.setdefault(body, {})
        sk = posekit.Skeleton.load(os.path.join(REPO, "AsCharged", "Poses", "%s_skeleton.json" % body))
        for obj, o in OBJECTS.items():
            for side in ("r", "l"):
                pose = posekit.solve(sk, {"fingers_" + side: o["curl"]})
                bones = {}
                for b in finger_bones(sk, side):
                    i = sk.names.index(b)
                    bones[b] = {"rot": list(pose.local_rot[i]), "pos": list(pose.local_pos[i])}
                if o["index"] is not None:
                    straighter = posekit.solve(sk, {"fingers_" + side: o["index"]})
                    for b in getattr(sk.map, "fingers_" + side)[0]:
                        i = sk.names.index(b)
                        bones[b] = {"rot": list(straighter.local_rot[i]), "pos": list(straighter.local_pos[i])}
                out[body]["%s_%s" % (obj, side.upper())] = bones
        print("%-9s %d poses x %d bones" % (body, len(out[body]), len(next(iter(out[body].values())))))
    old["objects"].update(OBJECTS)
    json.dump({"objects": old["objects"], "poses": out}, open(path, "w"), indent=1)


if __name__ == "__main__":
    main()
