"""Motion by measurement: play a stretch of the game at a fixed frame step and report where bodies freeze or pop.

    python AsCharged/Scripts/motion_probe.py --beat 11 --seconds 20 [--fps 60] [--human 300] [--name duel1]
    python AsCharged/Scripts/motion_probe.py --read devlog/motion/duel1.json      (report again, no play)

The human said (Nov 12) that characters "look like they are lagging, not the game". A still frame cannot show
that and a bot cannot feel it, so this writes down, for every displayed frame, where each fighter's capsule and
ten of its bones are, then counts:
  still frames   the body showed exactly the pose of the frame before (a statue; a living idle never does)
  pops           one frame in which a bone jumps and its neighbours do not (a snap between poses)
  capsule jumps  the whole body moved or turned faster than any walk allows
  freezes        frames in which the game's own hit-freeze held the world
Play runs with t.OverrideFPS, so each frame is exactly 1/fps of game time whatever the editor's real speed is:
the rows are what a player at that frame rate would be shown, one by one.
"""
import argparse
import json
import math
import os
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import uemcp  # noqa: E402

SAMPLER = os.path.join(ROOT, "AsCharged", "Scripts", "motion_probe_ue.py")
CONSOLE = "ConsoleToolset.ConsoleToolset.RunConsoleCommand"
WHO = {"p": "accused (player)", "e": "nearest enemy"}


def record(opts, path):
    client = uemcp.Client()
    if client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    if os.path.exists(path):
        os.remove(path)
    client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(1.5)
    commands = ["t.OverrideFPS %d" % opts.fps]
    if not opts.no_autoplay:
        commands += ["ac.AutoPlay 1", "ac.AutoHuman %d" % opts.human]
    if opts.beat >= 0:
        commands.append("ac.Beat %d" % opts.beat)
    commands += opts.console
    try:
        for command in commands:
            client.tool(CONSOLE, {"command": command})
        time.sleep(opts.lead)
        client.python(SAMPLER, {"frames": int(opts.seconds * opts.fps), "out": path.replace("\\", "/")})
        began = time.time()
        while not os.path.exists(path) and time.time() - began < opts.timeout:
            time.sleep(2.0)
        time.sleep(0.5)
    finally:
        try:
            client.tool(CONSOLE, {"command": "t.OverrideFPS 0"})
        finally:
            client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
    if not os.path.exists(path):
        raise SystemExit("no samples after %.0f s: is the game held (settings screen, pause)?" % opts.timeout)


def sub(a, b):
    return [a[0] - b[0], a[1] - b[1], a[2] - b[2]]


def length(v):
    return math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])


def runs(flags):
    """[(first index, count)] for each run of True."""
    found, start = [], None
    for index, flag in enumerate(flags + [False]):
        if flag and start is None:
            start = index
        elif not flag and start is not None:
            found.append((start, index - start))
            start = None
    return found


def analyse(data, fps):
    rows = data["rows"]
    if data.get("error"):
        print("sampler error:", data["error"])
    if len(rows) < 3:
        raise SystemExit("too few frames (%d)" % len(rows))
    frame_ms = 1000.0 / fps
    t0 = rows[0]["rt"]
    frozen = [row["dil"] < 0.01 for row in rows]
    report = {"frames": len(rows), "seconds": len(rows) / fps, "fps": fps,
              "freeze_frames": sum(frozen),
              "freezes": [{"at": round(rows[i]["rt"] - t0, 2), "ms": round(n * frame_ms)} for i, n in runs(frozen)]}
    tracks = {}
    for who in ("p", "e"):
        change, cap, turn, top_bone = [0.0], [0.0], [0.0], [""]
        present = [who in row for row in rows]
        for index in range(1, len(rows)):
            if not (present[index] and present[index - 1]):
                change.append(0.0), cap.append(0.0), turn.append(0.0), top_bone.append("")
                continue
            now, was = rows[index][who], rows[index - 1][who]
            cap.append(length(sub(now["c"], was["c"])))
            turn.append(abs((now["yaw"] - was["yaw"] + 180.0) % 360.0 - 180.0))
            worst, name = 0.0, ""
            for bone in data["bones"]:
                moved = length(sub(sub(now["b"][bone], now["c"]), sub(was["b"][bone], was["c"])))
                if moved > worst:
                    worst, name = moved, bone
            change.append(worst)
            top_bone.append(name)
        seen = sum(present)
        if seen < 3:
            continue
        live = [present[i] and not frozen[i] for i in range(len(rows))]
        still = [live[i] and i > 0 and change[i] < 0.03 and cap[i] < 0.03 and turn[i] < 0.05 for i in range(len(rows))]
        still_runs = sorted(runs(still), key=lambda r: -r[1])
        # A pop: this frame's change is large and at least four times both neighbours'.
        pops = []
        for index in range(2, len(rows) - 1):
            here = change[index]
            if live[index] and here > 6.0 * 60.0 / fps and here > 4.0 * max(change[index - 1], 0.3) and here > 4.0 * max(change[index + 1], 0.3):
                pops.append({"at": round(rows[index]["rt"] - t0, 2), "cm": round(here, 1), "bone": top_bone[index]})
        jumps = [{"at": round(rows[i]["rt"] - t0, 2), "cm": round(cap[i], 1)} for i in range(1, len(rows))
                 if live[i] and cap[i] > 480.0 / fps]
        spins = [{"at": round(rows[i]["rt"] - t0, 2), "deg": round(turn[i], 1)} for i in range(1, len(rows))
                 if live[i] and turn[i] > 720.0 / fps]
        moving = [cap[i] * fps for i in range(1, len(rows)) if live[i] and cap[i] * fps > 30.0]
        judder = 0.0
        if len(moving) > 10:
            steps = [abs(moving[i] - moving[i - 1]) for i in range(1, len(moving))]
            judder = (sum(steps) / len(steps)) / (sum(moving) / len(moving))
        live_count = max(sum(live), 1)
        tracks[who] = {"change": change, "cap": cap}
        report[who] = {
            "frames_seen": seen,
            "still_percent": round(100.0 * sum(still) / live_count, 1),
            "still_runs_over_100ms": sum(1 for _, n in still_runs if n * frame_ms >= 100.0),
            "longest_still": [{"at": round(rows[i]["rt"] - t0, 2), "ms": round(n * frame_ms)} for i, n in still_runs[:6]],
            "pops": sorted(pops, key=lambda p: -p["cm"])[:10], "pop_count": len(pops),
            "capsule_jumps": sorted(jumps, key=lambda j: -j["cm"])[:8], "capsule_jump_count": len(jumps),
            "spins": sorted(spins, key=lambda s: -s["deg"])[:8], "spin_count": len(spins),
            "walk_judder": round(judder, 3), "walk_frames": len(moving),
        }
    return report, tracks, frozen


def say(report):
    print("%d frames = %.1f s at %d fps" % (report["frames"], report["seconds"], report["fps"]))
    total = sum(f["ms"] for f in report["freezes"])
    print("hit-freezes: %d, %d ms in all (%.1f%% of the time); longest %d ms" % (
        len(report["freezes"]), total, 100.0 * report["freeze_frames"] / report["frames"],
        max([f["ms"] for f in report["freezes"]] or [0])))
    for who in ("p", "e"):
        if who not in report:
            continue
        r = report[who]
        print("\n%s (%d frames)" % (WHO[who], r["frames_seen"]))
        print("  still frames: %.1f%% of live frames; %d holds of 100 ms or more; longest: %s" % (
            r["still_percent"], r["still_runs_over_100ms"],
            ", ".join("%d ms at %.1fs" % (s["ms"], s["at"]) for s in r["longest_still"][:4]) or "none"))
        print("  pops: %d%s" % (r["pop_count"], "".join("\n    %.2fs  %s  %.1f cm in one frame" % (p["at"], p["bone"], p["cm"]) for p in r["pops"][:6])))
        print("  capsule jumps: %d%s" % (r["capsule_jump_count"], "".join("\n    %.2fs  %.1f cm in one frame" % (j["at"], j["cm"]) for j in r["capsule_jumps"][:4])))
        print("  spins: %d%s" % (r["spin_count"], "".join("\n    %.2fs  %.1f degrees in one frame" % (s["at"], s["deg"]) for s in r["spins"][:4])))
        print("  walk judder: %.3f over %d moving frames (0 is perfectly even)" % (r["walk_judder"], r["walk_frames"]))


def plot(report, tracks, frozen, path, fps):
    from PIL import Image, ImageDraw
    width, band, pad = 1800, 210, 46
    count = len(frozen)
    image = Image.new("RGB", (width, pad + band * len(tracks) + 30), (18, 18, 20))
    draw = ImageDraw.Draw(image)
    x_of = lambda index: pad + (width - 2 * pad) * index / max(count - 1, 1)
    for row, (who, track) in enumerate(tracks.items()):
        top = pad + row * band
        base = top + band - 36
        draw.text((pad, top - 4), "%s: movement of the fastest bone per frame, cm (grey: the capsule). Red: the game's hit-freeze. Flat at zero: a statue." % WHO[who], fill=(225, 222, 214))
        for start, n in runs(frozen):
            draw.rectangle([x_of(start), top + 14, x_of(start + n), base], fill=(120, 30, 26))
        scale = (band - 60) / 14.0
        for index in range(1, count):
            x = x_of(index)
            draw.line([x, base, x, base - min(track["change"][index], 14.0) * scale], fill=(236, 200, 120))
            y = base - min(track["cap"][index], 14.0) * scale
            draw.point([x, y], fill=(150, 150, 160))
        draw.line([pad, base, width - pad, base], fill=(90, 90, 96))
        for second in range(0, int(count / fps) + 1):
            x = x_of(second * fps)
            draw.line([x, base, x, base + 5], fill=(140, 140, 146))
            draw.text((x + 2, base + 6), "%ds" % second, fill=(140, 140, 146))
    image.save(path)
    print("\nplot:", path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--beat", type=int, default=-1)
    parser.add_argument("--seconds", type=float, default=20.0, help="game seconds to sample")
    parser.add_argument("--fps", type=int, default=60, help="the fixed frame step the game is played at")
    parser.add_argument("--human", type=int, default=0, help="reaction time of the test hand in ms (0: it meets every blow)")
    parser.add_argument("--no-autoplay", action="store_true", help="nobody presses anything")
    parser.add_argument("--console", action="append", default=[], help="extra console command before sampling (repeatable)")
    parser.add_argument("--lead", type=float, default=1.0, help="real seconds to wait before sampling starts")
    parser.add_argument("--timeout", type=float, default=600.0)
    parser.add_argument("--name", default="probe")
    parser.add_argument("--out", default=os.path.join(ROOT, "devlog", "motion"))
    parser.add_argument("--read", help="analyse this recording again instead of playing")
    opts = parser.parse_args()

    path = opts.read or os.path.join(opts.out, opts.name + ".json")
    if not opts.read:
        os.makedirs(opts.out, exist_ok=True)
        record(opts, path)
    with open(path, "r", encoding="utf8") as handle:
        data = json.load(handle)
    report, tracks, frozen = analyse(data, opts.fps)
    say(report)
    with open(os.path.splitext(path)[0] + "_report.json", "w", encoding="utf8") as handle:
        json.dump(report, handle, indent=1)
    plot(report, tracks, frozen, os.path.splitext(path)[0] + ".png", opts.fps)


if __name__ == "__main__":
    main()
