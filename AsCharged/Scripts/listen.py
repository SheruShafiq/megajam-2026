"""Record what the game sounds like while it plays itself in the editor, and measure it beat by beat.

    python AsCharged/Scripts/listen.py [--beat 2] [--until 9] [--timeout 300] [--out devlog/audio]

Nobody working on this at night can hear. The engine can record its own final mix, so this starts
play with the test hand on, records the main output to a WAV until the given beat has ended, and
reports for every beat: how loud it was (LUFS), its peak, and whether the mix ever hit full scale.
Beat boundaries come from the ACSTAT lines the game writes to its log.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import uemcp  # noqa: E402

LOG = os.path.join(ROOT, "AsCharged", "Saved", "Logs", "AsCharged.log")
START = """import unreal
world = unreal.UnrealEditorSubsystem().get_game_world()
unreal.AudioMixerLibrary.start_recording_output(world, 0.0, None)
"started"
"""
STOP = """import unreal
world = unreal.UnrealEditorSubsystem().get_game_world()
unreal.AudioMixerLibrary.stop_recording_output(world, unreal.AudioRecordingExportType.WAV_FILE, "{name}", "", None, None)
"stopped"
"""


def measure(path, start, length):
    """Loudness and peak of one stretch of the recording."""
    command = ["ffmpeg", "-hide_banner", "-nostats", "-ss", f"{start:.2f}", "-t", f"{length:.2f}", "-i", path,
               "-af", "ebur128=peak=true", "-f", "null", "-"]
    text = subprocess.run(command, capture_output=True, text=True).stderr
    loud = re.findall(r"I:\s+(-?[0-9.]+) LUFS", text)
    peak = re.findall(r"Peak:\s+(-?[0-9.]+) dBFS", text)
    return (float(loud[-1]) if loud else None), (float(peak[-1]) if peak else None)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--beat", type=int, default=-1)
    parser.add_argument("--until", type=int, default=22)
    parser.add_argument("--timeout", type=float, default=320.0)
    parser.add_argument("--out", default=os.path.join(ROOT, "devlog", "audio"))
    parser.add_argument("--name", default="mix")
    opts = parser.parse_args()
    os.makedirs(opts.out, exist_ok=True)
    here = os.path.join(opts.out, "_listen_tmp")
    os.makedirs(here, exist_ok=True)

    def py(text, label):
        path = os.path.join(here, label + ".py")
        with open(path, "w", encoding="utf8") as handle:
            handle.write(text)
        return client.python(path)

    client = uemcp.Client()
    if client.tool("EditorToolset.EditorAppToolset.IsPIERunning", {}):
        client.tool("EditorToolset.EditorAppToolset.StopPIE", {})
        time.sleep(1.0)
    offset = os.path.getsize(LOG) if os.path.exists(LOG) else 0
    client.tool("EditorToolset.EditorAppToolset.StartPIE", {})
    time.sleep(1.5)
    client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.AutoPlay 1"})
    if opts.beat >= 0:
        client.tool("ConsoleToolset.ConsoleToolset.RunConsoleCommand", {"command": "ac.Beat %d" % opts.beat})
    py(START, "start")
    began = time.time()

    rows, done = [], False
    while time.time() - began < opts.timeout and not done:
        time.sleep(3.0)
        with open(LOG, "r", encoding="utf8", errors="replace") as handle:
            handle.seek(offset)
            text = handle.read()
        rows = [dict((k, float(v)) for k, v in re.findall(r"(\w+)=([\d.]+)", line)) for line in text.splitlines() if "ACSTAT" in line]
        done = any(int(row["beat"]) == opts.until for row in rows)
    time.sleep(0.5)
    py(STOP.format(name=opts.name), "stop")
    time.sleep(2.0)
    client.tool("EditorToolset.EditorAppToolset.StopPIE", {})

    # The engine only writes into its own bounce folder; the file is moved from there.
    bounced = os.path.join(ROOT, "AsCharged", "Saved", "BouncedWavFiles", opts.name + ".wav")
    wav = os.path.join(opts.out, opts.name + ".wav")
    if os.path.exists(bounced):
        shutil.move(bounced, wav)
    if not os.path.exists(wav):
        print("no recording at", wav)
        return 1
    whole_loud, whole_peak = measure(wav, 0.0, 100000.0)
    print("recording: %s, whole: %s LUFS, true peak %s dBFS" % (wav, whole_loud, whole_peak))
    print("%-5s %8s %8s %8s" % ("beat", "seconds", "LUFS", "peak"))
    at = 0.0
    report = []
    for index, row in enumerate(rows):
        length = row["seconds"]
        if index == 0 and opts.beat >= 0:
            length = max(length, 0.0)
        if length > 0.6:
            loud, peak = measure(wav, at, length)
            print("%-5d %8.1f %8s %8s" % (int(row["beat"]), length, "%.1f" % loud if loud is not None else "-", "%.1f" % peak if peak is not None else "-"))
            report.append({"beat": int(row["beat"]), "seconds": length, "lufs": loud, "peak": peak})
        at += length
    with open(os.path.join(opts.out, opts.name + ".json"), "w", encoding="utf8") as handle:
        json.dump({"lufs": whole_loud, "true_peak": whole_peak, "beats": report}, handle, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
