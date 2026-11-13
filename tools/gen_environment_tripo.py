"""Generate the requested environment props, one paid task per object.

Preview the plan (no network or credits):
    python tools/gen_environment_tripo.py
Run it from a terminal with Tripo API access:
    python tools/gen_environment_tripo.py --execute

Existing successful jobs are skipped. An interrupted submission is never retried
automatically. Original Tripo artifacts, previews, logs and receipts are retained.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
from datetime import datetime, timezone

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Handoff/props_in"
MANIFEST = OUT / "tripo_environment.json"
STATE = OUT / "tripo_environment.state.json"
LEDGER = ROOT / "devlog/tripo-generations.jsonl"


def write_json(path, value):
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")
    temporary.replace(path)


def cli_command():
    executable = shutil.which("tripo")
    if not executable:
        raise RuntimeError("Tripo CLI is not installed or on PATH.")
    if os.name == "nt":
        # Call Node directly: prompts never pass through cmd.exe or PowerShell.
        entry = Path(executable).parent / "node_modules/tripo-cli/dist/cli.js"
        node = shutil.which("node")
        if not entry.is_file() or not node:
            raise RuntimeError("Cannot locate the npm Tripo CLI entry point or Node.")
        return [node, str(entry)]
    return [executable]


def call(command, arguments, log=None):
    environment = os.environ.copy()
    environment["TRIPO_CLIENT_APP"] = "codex"
    result = subprocess.run(
        command + arguments + ["--json", "--no-open"], cwd=ROOT,
        env=environment, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE if log else None,
        text=True, encoding="utf-8", errors="replace",
    )
    if log:
        log.write_text(result.stdout + "\n" + (result.stderr or ""), encoding="utf-8")
    lines = [line for line in result.stdout.splitlines() if line.strip()]
    try:
        data = json.loads(lines[-1])
    except (IndexError, json.JSONDecodeError):
        raise RuntimeError(f"Tripo returned no JSON (exit {result.returncode}). See {log}.")
    if result.returncode or data.get("error"):
        raise RuntimeError(json.dumps(data, ensure_ascii=False))
    return data


def verify_glb(path):
    raw = path.read_bytes()
    if len(raw) < 20:
        raise RuntimeError(f"Truncated GLB: {path}")
    magic, version, length, size, chunk = struct.unpack_from("<4sIIII", raw)
    if magic != b"glTF" or version != 2 or length != len(raw) or chunk != 0x4E4F534A:
        raise RuntimeError(f"Invalid GLB: {path}")
    model = json.loads(raw[20:20 + size])
    if not model.get("meshes") or not model.get("textures") or not model.get("images"):
        raise RuntimeError(f"GLB has no mesh or textures: {path}")
    for image in model["images"]:
        if "bufferView" not in image and not image.get("uri", "").startswith("data:"):
            raise RuntimeError(f"GLB texture is external; cannot deliver it as one file: {path}")
    for buffer in model.get("buffers", []):
        if buffer.get("uri") and not buffer["uri"].startswith("data:"):
            raise RuntimeError(f"GLB geometry references an external buffer: {path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--execute", action="store_true")
    parser.add_argument("--limit", type=int, help="Run only this many unfinished pieces.")
    options = parser.parse_args()
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    state = json.loads(STATE.read_text(encoding="utf-8")) if STATE.exists() else {"jobs": {}}
    command = cli_command()
    remaining = [job for job in manifest["jobs"] if state["jobs"].get(job["name"], {}).get("status") != "succeeded"]
    if options.limit is not None:
        if options.limit < 1:
            parser.error("--limit must be positive")
        remaining = remaining[:options.limit]
    if not remaining:
        print("All requested pieces have already completed.")
        return
    plans = []
    for job in remaining:
        destination = OUT / (job["name"] + ".glb")
        if destination.exists() or job["name"] in state["jobs"]:
            raise RuntimeError(f"{job['name']}: existing file or interrupted task; inspect it before continuing.")
        prompt = job["prompt"] + manifest["style_suffix"]
        args = ["make", prompt, "--model", manifest["model"], "--name", job["name"],
                "--out", str(OUT / "tripo" / job["name"])]
        for key, value in manifest["params"].items():
            args.extend(["--param", f"{key}={json.dumps(value) if isinstance(value, bool) else value}"])
        plan = call(command, args + ["--dry-run"])
        if not plan.get("valid") or plan.get("errors") or plan.get("warnings"):
            raise RuntimeError(f"{job['name']}: preflight needs review: {json.dumps(plan)}")
        estimate = plan.get("generation_credits_estimate")
        if not isinstance(estimate, (int, float)):
            raise RuntimeError("Cost is not estimated; no paid task will be submitted.")
        plans.append((job, args, estimate, prompt))
    total = sum(item[2] for item in plans)
    print(f"Validated {len(plans)} separate textured GLB jobs; model {manifest['model']}; estimated {total:g} credits.", flush=True)
    for job, _, estimate, _ in plans:
        print(f"  {job['section']}: {job['name']}.glb ({estimate:g} credits)")
    if not options.execute:
        print("Plan only. No network calls, no paid generation. Add --execute to run.")
        return
    balance = call(command, ["balance"])
    available = float(balance["balance"])
    baseline = float(state.get("initial_balance", available + float(balance.get("frozen", 0))))
    reserve = baseline * 0.20
    if available - total < reserve:
        raise RuntimeError(f"Need {total:g} credits plus {reserve:g} reserved; available {available:g}. No tasks submitted.")
    state["initial_balance"] = baseline
    for job, args, estimate, prompt in plans:
        available = float(call(command, ["balance"])["balance"])
        if available - estimate < reserve:
            raise RuntimeError(f"Stopped before {job['name']}: preserving the 20% credit reserve.")
        artifacts = OUT / "tripo" / job["name"]
        artifacts.mkdir(parents=True, exist_ok=True)
        record = {"status": "submitting", "prompt": prompt, "model": manifest["model"],
                  "section": job["section"], "estimated_credits": estimate,
                  "balance_before": available,
                  "started_utc": datetime.now(timezone.utc).isoformat()}
        state["jobs"][job["name"]] = record
        write_json(STATE, state)  # A lost response must never cause a duplicate paid task.
        print(f"Generating {job['name']}...", flush=True)
        result = call(command, args + ["--yes"], artifacts / "cli.log")
        record.update(status="downloaded", result=result)
        write_json(STATE, state)
        receipt = {**record, "name": job["name"], "credits_consumed": result.get("credits_consumed")}
        with LEDGER.open("a", encoding="utf-8") as handle:
            handle.write(json.dumps(receipt) + "\n")
        cost = result.get("credits_consumed")
        projected = available - cost if isinstance(cost, (int, float)) else "unknown"
        with (ROOT / "DEVLOG.md").open("a", encoding="utf-8") as handle:
            handle.write(
                f"\n- {record['started_utc']} Tripo environment prop `{job['name']}` for {job['section']}. "
                f"Model `{manifest['model']}`, task `{result.get('task_id')}`, cost {cost} credits; "
                f"balance before {available:g}, projected after this task {projected}. "
                f"Prompt: {prompt}. Full receipt: `devlog/tripo-generations.jsonl`.\n"
            )
        model = Path(result["model_file"])
        if not model.is_absolute():
            model = ROOT / model
        verify_glb(model)
        destination = OUT / (job["name"] + ".glb")
        with destination.open("xb") as target, model.open("rb") as source:
            shutil.copyfileobj(source, target)
        record.update(status="succeeded", delivered_file=str(destination))
        write_json(STATE, state)
        print(f"Saved {destination}", flush=True)


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, OSError, ValueError, KeyError) as error:
        print(f"Stopped: {error}", file=sys.stderr)
        sys.exit(1)
