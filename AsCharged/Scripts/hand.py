"""Let a simulated person play the film in the editor and report what happened to them.

    python AsCharged/Scripts/hand.py --reaction 300 [--beat 11] [--until 16] [--timeout 600] [--still out.png]

The game's test hand (ac.AutoPlay) is perfect: it meets every blow, so it never sees a hit, a fall
or a retake. With ac.AutoHuman N it answers a tell N milliseconds later on average (spread 16 %),
and one time in twenty-five not at all. The game writes one ACSTAT line to its log each time a beat
ends: seconds in the beat, blows met, blows taken, the take number so far.
This reads those lines back. It is a sanity check with an assumed hand, not a measurement of people.
"""
import argparse
import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import uemcp  # noqa: E402

LOG = os.path.join(ROOT, "AsCharged", "Saved", "Logs", "AsCharged.log")
NAMES = {0: "practice", 1: "title", 2: "court", 3: "count 1", 4: "fragment 1", 5: "count 2", 6: "fragment 2",
         7: "count 3", 8: "fragment 3", 9: "court turns", 10: "home", 11: "duel 1 (parry only)",
         12: "brother enters", 13: "duel 2 (blades and bullets)", 14: "he draws", 15: "duel 3 (sword out)",
         16: "wife falls", 17: "roof (pistols)", 18: "brother falls", 19: "fire", 20: "count 4",
         21: "last charge", 22: "verdict", 23: "end"}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--reaction", type=int, default=300, help="mean milliseconds from tell to press; 0 is the perfect hand")
    parser.add_argument("--beat", type=int, default=-1, help="start at this beat (default: from the title)")
    parser.add_argument("--until", type=int, default=22, help="stop when this beat has ended")
    parser.add_argument("--timeout", type=float, default=600.0)
    parser.add_argument("--fps", type=int, default=60,
                        help="fixed frame step for the run (t.OverrideFPS): the editor in the background runs at about 11 real frames "
                             "a second, which no timing can be read from; with this each frame is exactly 1/fps of game time. 0: off")
    parser.add_argument("--still", help="save the game's picture here if the run times out")
    opts = parser.parse_args()

    client = uemcp.Client()
    if client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    start = os.path.getsize(LOG) if os.path.exists(LOG) else 0
    client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(1.5)
    steps = ("t.OverrideFPS %d" % opts.fps,) if opts.fps > 0 else ()
    for command in steps + ("ac.AutoPlay 1", "ac.AutoHuman %d" % opts.reaction) + (("ac.Beat %d" % opts.beat,) if opts.beat >= 0 else ()):
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": command})

    began = time.time()
    rows, done = [], False
    while time.time() - began < opts.timeout and not done:
        time.sleep(4.0)
        with open(LOG, "r", encoding="utf8", errors="replace") as handle:
            handle.seek(start)
            text = handle.read()
        rows = [dict((k, float(v)) for k, v in re.findall(r"(\w+)=([\d.]+)", line)) for line in text.splitlines() if "ACSTAT" in line]
        done = any(int(row["beat"]) == opts.until for row in rows)
    if not done and opts.still:
        try:
            worlds = client.tool("SceneCaptureToolset.SceneCaptureToolset.ListWorlds", {})
            world = next(w["world"] for w in worlds if w["worldType"] == "PIE")
            client.tool("SceneCaptureToolset.SceneCaptureToolset.CaptureGameViewport", {"world": world, "maxResolution": 1280}, save_to=opts.still)
        except Exception as error:  # the picture is a help, not the result
            print("still failed:", error)
    if opts.fps > 0:
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "t.OverrideFPS 0"})   # the editor keeps it otherwise
    client.tool("EditorToolset.EditorAppToolset.StopPIE", {})

    print("hand %d ms: %s after %.0f s" % (opts.reaction, "finished" if done else "TIMED OUT", time.time() - began))
    print("%-30s %8s %5s %6s %7s %8s %8s" % ("beat", "seconds", "met", "taken", "retakes", "blocked", "slipped"))
    take = 1
    total_met = total_taken = 0
    for row in rows:
        beat = int(row["beat"])
        retakes = int(row["take"]) - take
        take = int(row["take"])
        if row["met"] or row["taken"] or retakes:
            print("%-30s %8.1f %5d %6d %7d" % (NAMES.get(beat, str(beat)), row["seconds"], row["met"], row["taken"], retakes))
        total_met += int(row["met"])
        total_taken += int(row["taken"])
    blows = total_met + total_taken
    print("%-30s %8s %5d %6d %7d   met %.0f %%" % ("all", "", total_met, total_taken, take - 1, 100.0 * total_met / blows if blows else 0.0))
    return 0 if done else 1


if __name__ == "__main__":
    sys.exit(main())
