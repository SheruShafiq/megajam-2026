"""Draw a BVH (or any armature clip Blender imports) as stick figures, side-on and from the front.

  blender --background --python Handoff/anim/scripts/bvh_sheet.py -- <clip.bvh> <sheet.png> [--frames 12]

Also prints the right hand's height over time, so a wind-up and the blow can be read as numbers:
the frame where the hand is highest, and the frame where it falls fastest. Written during the jam (2026-11-12).
"""
import json
import os
import subprocess
import sys

import bpy

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]
count = int(argv[argv.index("--frames") + 1]) if "--frames" in argv else 12

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_anim.bvh(filepath=src, global_scale=0.01, update_scene_fps=True, update_scene_duration=True)
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
scene = bpy.context.scene
act = arm.animation_data.action if arm.animation_data else None
first, last = (int(act.frame_range[0]), int(act.frame_range[1])) if act else (scene.frame_start, scene.frame_end)
fps = scene.render.fps / scene.render.fps_base


def find(*names):
    for n in names:
        for b in arm.pose.bones:
            if b.name.lower() == n.lower():
                return b.name
    return None


LINKS = [("Hips", "Spine1"), ("Spine1", "Chest"), ("Chest", "Neck1"), ("Neck1", "Head"), ("Head", "HeadEnd"),
         ("Chest", "LeftArm"), ("LeftArm", "LeftForeArm"), ("LeftForeArm", "LeftHand"), ("LeftHand", "LeftHandMiddleEnd"),
         ("Chest", "RightArm"), ("RightArm", "RightForeArm"), ("RightForeArm", "RightHand"), ("RightHand", "RightHandMiddleEnd"),
         ("Hips", "LeftLeg"), ("LeftLeg", "LeftShin"), ("LeftShin", "LeftFoot"), ("LeftFoot", "LeftToeEnd"),
         ("Hips", "RightLeg"), ("RightLeg", "RightShin"), ("RightShin", "RightFoot"), ("RightFoot", "RightToeEnd")]
names = sorted({n for pair in LINKS for n in pair if find(n)})

frames = {}
for f in range(first, last + 1):
    scene.frame_set(f)
    frames[f] = {n: list(arm.matrix_world @ arm.pose.bones[find(n)].head) for n in names}

# The hand's track: highest point (top of the wind-up) and fastest fall (the blow).
hand = [(f, frames[f]["RightHand"][2]) for f in sorted(frames)]
top = max(hand, key=lambda x: x[1])
falls = [(hand[i][0], (hand[i - 1][1] - hand[i][1]) * fps) for i in range(1, len(hand))]
blow = max(falls, key=lambda x: x[1])
print("BVH frames %d..%d at %.0f fps (%.2f s); right hand highest at frame %d (%.2f s, %.2f m); falls fastest at frame %d "
      "(%.2f s, %.1f m/s)" % (first, last, fps, (last - first) / fps, top[0], (top[0] - first) / fps, top[1], blow[0],
                             (blow[0] - first) / fps, blow[1]))
track = " ".join("%.2f" % h for _, h in hand[::3])
print("BVH right hand height every 3 frames: " + track)

out = os.path.splitext(dst)[0] + "_points.json"
picks = [first + round(i * (last - first) / (count - 1)) for i in range(count)]
with open(out, "w") as fh:
    json.dump({"fps": fps, "first": first, "links": [p for p in LINKS if find(p[0]) and find(p[1])],
               "frames": {str(f): frames[f] for f in picks}, "top": top[0], "blow": blow[0]}, fh)
draw = os.path.join(os.path.dirname(os.path.abspath(__file__)), "draw_sticks.py")
subprocess.run(["python", draw, out, dst], check=True)   # the system Python has PIL; Blender's does not

