"""Film the figures in their engine look (rim and outline materials) side by side, in the film's dark, as a short video.

  set UE_MCP_URL=http://127.0.0.1:<probe port>/mcp
  python Handoff/art/scripts/film_figures.py --out Handoff/art/figures_in_action.mp4 [--fps 15] [--width 1280]

Stage: ue_figure_stage.py (floor, lamps, both bodies with MI_<Body>_Rim on every slot and MI_<Body>_Outline as the
overlay, a pistol on the right hand at each body's grip, shown only in the aim). Each frame: every body's clip and time
are set the way shoot.py sets them (SetProperties on AnimationData), then one capture. SEGMENTS below say which clip
plays for how long; the camera drifts slowly round the pair. Frames in Handoff/art/_film, joined by ffmpeg.
Written during the jam (2026-11-12).
"""
import argparse
import json
import math
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, "tools"))
import uemcp  # noqa: E402

O = [40000, 0, 0]
FLOOR_Z = float(os.environ.get("FIG_FLOOR_Z", "-5"))
BODIES = [
    {"label": "WifeV2", "mesh": "/Game/Characters/WifeV2/wifev2_ue/SkeletalMeshes/SK_WifeV2", "at": [-75, 0], "yaw": 0,
     "outline": "/Game/Look/Figure/MI_WifeV2_Outline", "grip_from": "wife",
     "grip_loc": [-0.46, -4.55, 8.11]},
    {"label": "ProtagonistV1", "mesh": "/Game/Characters/ProtagonistV1/protagonistv1_ue/SkeletalMeshes/SK_ProtagonistV1", "at": [75, 0], "yaw": 0,
     "outline": "/Game/Look/Figure/MI_ProtagonistV1_Outline", "grip_from": "accused",
     "grip_loc": [-0.17, -4.02, 11.11]},
]
if os.environ.get("FIG_SET", "v3") == "v3":   # the human's Meshy models (Nov 13): grips start from the donor body's
    BODIES = [                                  # and are checked close up (ue_fist_centre.py) before they are trusted
        {"label": "VeeV3", "mesh": "/Game/Characters/VeeV3/veev3_ue/SkeletalMeshes/SK_VeeV3", "at": [-75, 0], "yaw": 0,
         "outline": "/Game/Look/Figure/MI_VeeV3_Outline", "grip_from": "wife",
         "grip_loc": [float(v) for v in os.environ.get("FIG_GRIP_VEE", "-0.9,-4.0,7.7").split(",")]},
        {"label": "ClydeV2", "mesh": "/Game/Characters/ClydeV2/clydev2_ue/SkeletalMeshes/SK_ClydeV2", "at": [75, 0], "yaw": 0,
         "outline": "/Game/Look/Figure/MI_ClydeV2_Outline", "grip_from": "accused", "pistol": "/Game/Held/PistolClyde/PistolClyde/StaticMeshes/PistolClyde",
         "grip_loc": [float(v) for v in os.environ.get("FIG_GRIP_CLYDE", "0.6,-2.5,11.5").split(",")]},
    ]
if os.environ.get("FIG_SET") == "npc":    # the brother and the two elders (Nov 13); no pistols
    BODIES = [{"label": n, "mesh": "/Game/Characters/%s/%s_ue/SkeletalMeshes/SK_%s" % (n, n.lower(), n), "at": [x, 0], "yaw": 0,
               "outline": "/Game/Look/Figure/MI_%s_Outline" % n, "grip_from": g, "grip_loc": [0.6, -2.5, 11.5]}
              for n, x, g in (("ElderWoman", -150, "wife"), ("BrotherV2", 0, "accused"), ("ElderMan", 150, "accused"))]
SEGMENTS = [("Idle", 2.0, False), ("Walk_F", 2.4, False), ("Pistol_Walk_Held", 2.4, True), ("Pistol_Aim_Held", 2.0, True),
            ("Pistol_Fire_Held", 0.7, True), ("Pistol_Aim_Held", 1.2, True)]
if os.environ.get("FIG_SET") == "npc":
    SEGMENTS = [("Idle", 2.5, False), ("Walk_F", 3.5, False)]
LAMPS = [[-260, 320, 260, 45.0, [1.0, 0.78, 0.5], 1200.0],     # warm key, front left
         [0, -260, 240, 70.0, [0.55, 0.65, 1.0], 1200.0],      # cool back light: the rim reads against it
         [260, 260, 120, 12.0, [1.0, 0.85, 0.7], 900.0]]       # a faint fill, front right


def call(fn, *a, **k):
    for _ in range(60):
        try:
            return fn(*a, **k)
        except RuntimeError as e:
            if "slow task" in str(e) or "in flight" in str(e):
                time.sleep(5)
                continue
            raise


def look(cam, tgt):
    d = [t - c for t, c in zip(tgt, cam)]
    return {"pitch": math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))), "yaw": math.degrees(math.atan2(d[1], d[0])), "roll": 0.0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--fps", type=int, default=15)
    ap.add_argument("--width", type=int, default=1280)
    ap.add_argument("--only-frame", type=float, help="one test frame at this time (s), saved next to --out")
    ap.add_argument("--rim-strength", type=float)
    a = ap.parse_args()
    c = uemcp.Client(timeout=600)
    grips = json.load(open(os.path.join(REPO, "Handoff", "held", "grips.json"), encoding="utf-8"))
    bodies = []
    for b in BODIES:
        bb = dict(b)
        bb["held"] = {"mesh": b.get("pistol", "/Game/Held/Pistol/Pistol/StaticMeshes/Pistol"), "bone": "hand_r", "loc": b["grip_loc"],
                      "rot": grips[b["grip_from"]]["r_fist"]["rotation_xyzw"]}
        bodies.append(bb)
    st = call(c.python, os.path.join(HERE, "ue_figure_stage.py"), {"origin": O, "bodies": bodies, "lamps": LAMPS, "dark": True,
                                                                     "floor": "/Game/Look/MI_FloorWood", "floor_z": FLOOR_Z})
    worlds = call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
    world = next(w["world"] for w in worlds if w["worldType"] == "Editor")
    frames_dir = os.path.join(os.path.dirname(os.path.abspath(a.out)), "_film")
    os.makedirs(frames_dir, exist_ok=True)
    total = sum(s[1] for s in SEGMENTS)
    times = [a.only_frame] if a.only_frame is not None else [i / a.fps for i in range(int(total * a.fps))]
    held_shown = None
    for fi, t in enumerate(times):
        acc, seg = 0.0, SEGMENTS[-1]
        for s in SEGMENTS:
            if t < acc + s[1]:
                seg = s
                break
            acc += s[1]
        clip, local_t, show = seg[0], t - acc, seg[2]
        for b in BODIES:
            anim = "/Game/Anim/%s/A_%s" % (b["label"], clip)
            call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
                "instance": {"refPath": st["bodies"][b["label"]] + ".SkeletalMeshComponent0"},
                "values": json.dumps({"AnimationMode": "AnimationSingleNode", "AnimationData": {
                    "AnimToPlay": anim + "." + anim.rsplit("/", 1)[1], "bSavedLooping": True, "bSavedPlaying": False,
                    "SavedPosition": local_t + 0.5, "SavedPlayRate": 1.0}})})
        if show != held_shown:
            for b in BODIES:
                call(c.tool, "EditorToolset.ObjectToolset.SetProperties", {
                    "instance": {"refPath": st["held"][b["label"]] + ".StaticMeshComponent0"},
                    "values": json.dumps({"bVisible": bool(show), "bHiddenInGame": not show})})
            held_shown = show
        # a slow drift round the pair, ending at three-quarters: the sight-line aim hides the face from the front
        ang = math.radians(-20 + 75 * (0.5 - 0.5 * math.cos(math.pi * t / total)))
        r = 600.0
        cam = [O[0] + r * math.sin(ang), O[1] + r * math.cos(ang), O[2] + 150]
        tgt = [O[0], O[1], O[2] + 88]
        f = os.path.join(frames_dir, "f_%04d.png" % fi) if a.only_frame is None else os.path.splitext(a.out)[0] + "_test.png"
        call(c.tool, "SceneCaptureToolset.SceneCaptureToolset.Capture", {
            "world": world, "camera": {"location": {"x": cam[0], "y": cam[1], "z": cam[2]}, "rotation": look(cam, tgt),
                                       "projectionMode": "Perspective", "fOV": 44.0},
            "mode": "Lit", "options": {"width": a.width, "height": a.width * 9 // 16, "screenPercentage": 1.0, "visualizationSubMode": ""}},
            save_to=f)
        if fi % 15 == 0:
            print("frame %d / %d  (%s %.2f s)" % (fi, len(times), clip, local_t), flush=True)
    if a.only_frame is None:
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(a.fps), "-i", os.path.join(frames_dir, "f_%04d.png"),
                        "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "18", a.out], check=True)
        print("video", a.out)


if __name__ == "__main__":
    main()
