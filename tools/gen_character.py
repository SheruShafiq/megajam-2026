"""Text prompt to a rigged humanoid for Unreal, in one command (Hyper3D Rodin).

Tool script prepared before the jam (Official Rules 7h). It holds no game content.
Development-time only: the game never calls Hyper3D (CLAUDE.md rule 8).

It drives the `hyper3d` CLI (npm @hyper3d/cli, already logged in; no key is read or stored here):

  1. hyper3d generate   text -> model                         (paid)
  2. hyper3d poll       wait for it                           (free)
  3. hyper3d rigging    Unreal skeleton template, FBX export  (paid)
  4. hyper3d poll       wait for it                           (free)
  5. hyper3d result     signed URLs -> files saved locally    (free)

  python tools/gen_character.py make --name suit_man --place "the accused, player body" \
      --prompt "slim adult man in a plain dark suit, A-pose, neutral face"
  python tools/gen_character.py make ... --dry-run          print the exact calls and the cost; send nothing
  python tools/gen_character.py rig <generation-id> --name suit_man --place "..."   rig a model made earlier
  python tools/gen_character.py fetch <generation-id> --name suit_man               download a finished job
  python tools/gen_character.py balance                     credits left (free)

Safety rails (same idea as tools/fal.py):
  * Before 2026-11-12 00:00 ET every paid step is refused. There is no override: CLAUDE.md allows no
    paid generation before the contest period. --dry-run, balance and fetch work at any time.
  * --place is required for paid steps: every paid call needs a named place in the game first.
  * The estimate is checked against --max-credits (default 1.5), and against the budget floor:
    it refuses if the spend would leave under 20% of the Rodin budget (--budget, default 208).
  * One attempt. Nothing is retried. Each generation id is printed and logged the moment it exists,
    so a timeout never orphans a paid job: finish it with `rig` or `fetch`.
  * The credit balance is read before and after; the measured difference is what gets logged.
  * Every paid step is appended to devlog/rodin-generations.jsonl and to the "Generation ledger"
    table in DEVLOG.md.

Outputs go to generated/rodin/<time>_<name>/ with job.json (prompt, settings, ids, cost) beside them.

UNVERIFIED until the first real run (nothing could be sent before the contest period):
  * COSTS below come from the pre-jam research digest, not from the CLI, which prints no prices.
    The first real run measures them; correct the table if the measured cost differs.
  * Rigging wants a generation with "confirmed geometry". Whether a fresh `generate` result counts is
    not known. If rigging refuses the id, download the model (`fetch`) and rig the file: `rig --model`.
  * The Unreal template is expected to give the 89-bone UE5 skeleton; check with
    tools/pose/ue_dump_skeleton.py after import. CLAUDE.md says Blender FBX arrives with bone scale 100;
    whether Rodin's FBX does is unknown, so --rig-format glb is there as the fallback.
"""
import argparse
import datetime as dt
import json
import os
import re
import shutil
import subprocess
import sys
import urllib.parse
import urllib.request

# 2026-11-12 00:00 ET. US daylight saving ended 2026-11-01, so ET is UTC-5 on that date.
JAM_START_UTC = dt.datetime(2026, 11, 12, 5, 0, tzinfo=dt.timezone.utc)
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG_PATH = os.path.join(REPO, "devlog", "rodin-generations.jsonl")
DEVLOG_PATH = os.path.join(REPO, "DEVLOG.md")
LEDGER_HEADING = "## Generation ledger"

# Credits per call. Source: devlog/research/2026-11-11-pre-jam-research.md ("0.5 credits per Gen-2.5
# generation; rigging 0.5 credits"). Tiers are not priced separately there, so every tier carries the
# same figure until a real run measures it.
COSTS = {
    "generate": {"Gen-2.5-Extreme-Low": 0.5, "Gen-2.5-Medium": 0.5, "Gen-2.5-High": 0.5},
    "rigging": 0.5,
}
TIERS = list(COSTS["generate"])
# Names the service accepts (the CLI help lists "ue", which the API rejects; fixed 2026-11-12 after the first real run).
BONE_TEMPLATES = ["human_UE", "human", "human_Unity", "human_ActorCore"]


def die(msg, code=1):
    print(msg, file=sys.stderr)
    sys.exit(code)


def cli_prefix():
    """The command that starts the hyper3d CLI. Node is called directly on the CLI's entry file, so
    the prompt never passes through cmd.exe quoting (the npm shim is a .cmd on Windows)."""
    shim = shutil.which("hyper3d")
    if not shim:
        die("hyper3d CLI not found. Install: npm install --global @hyper3d/cli, then: hyper3d auth login")
    entry = os.path.join(os.path.dirname(shim), "node_modules", "@hyper3d", "cli", "dist", "index.js")
    node = shutil.which("node")
    if node and os.path.isfile(entry):
        return [node, entry]
    return [shim]


def shown(args):
    """A command as it would be typed in a shell."""
    return "hyper3d " + " ".join('"%s"' % a if re.search(r"[\s\"&|<>^]", a) else a for a in args)


def hyper3d(args, timeout=120):
    """Run one CLI command with JSON output; return the parsed result. Never retries."""
    env = dict(os.environ, HYPER3D_UPDATE_CHECK="0")
    try:
        p = subprocess.run(cli_prefix() + args + ["--output", "json"], capture_output=True, text=True,
                           encoding="utf-8", errors="replace", timeout=timeout, env=env)
    except subprocess.TimeoutExpired:
        die("Timed out after %ds: %s\nDo NOT resubmit: check the job on hyper3d.ai first." % (timeout, shown(args)))
    if p.returncode != 0:
        die("hyper3d failed (exit %d): %s\n%s" % (p.returncode, shown(args), (p.stderr or p.stdout).strip()[:800]))
    try:
        return json.loads(p.stdout)
    except json.JSONDecodeError:
        die("hyper3d returned something that is not JSON for: %s\n%s" % (shown(args), p.stdout[:800]))


def balance():
    """(subscription credits, regular credits). Free."""
    acc = hyper3d(["auth", "status"])
    if not acc.get("authenticated", True):
        die("Not logged in: hyper3d auth login")
    w = acc.get("wallet", {})
    return float(w.get("subscription_balance") or 0), float(w.get("balance") or 0)


def jam_guard():
    if dt.datetime.now(dt.timezone.utc) < JAM_START_UTC:
        die("Refusing: before 2026-11-12 00:00 ET no paid generation and no game content may be made\n"
            "(CLAUDE.md STOP rule 1 and spend rules). There is no override. Use --dry-run to see the plan.")


def safe_name(name):
    s = re.sub(r"[^A-Za-z0-9_-]+", "_", name).strip("_")
    if not s:
        die("--name needs letters or digits.")
    return s


def out_dir_for(a):
    if a.out:
        return os.path.abspath(a.out)
    stamp = dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    return os.path.join(REPO, "generated", "rodin", "%s_%s" % (stamp, safe_name(a.name)))


def generate_args(a):
    args = ["generate", "--prompt", a.prompt, "--tier", a.tier, "--mesh-mode", a.mesh_mode, "--format", a.format]
    if a.quality:
        args += ["--quality", str(a.quality)]
    return args


def rigging_args(a, source):
    """source is a generation id, or ('--model', path) for a local file."""
    head = ["rigging"] + (list(source) if isinstance(source, tuple) else [source])
    return head + ["--bone-template", a.bone_template, "--skinning-method", a.skinning, "--format", a.rig_format]


def check_spend(steps, a, have):
    """steps: list of (label, credits). Prints the estimate; returns the total. Refuses when over."""
    total = sum(c for _, c in steps)
    sub, reg = have
    floor = 0.2 * a.budget
    for label, c in steps:
        print("  %-10s %.2f credits" % (label, c))
    print("  estimate   %.2f credits (cap %.2f). Balance: %.1f subscription + %.1f regular." % (total, a.max_credits, sub, reg))
    problems = []
    if total > a.max_credits:
        problems.append("estimate %.2f is over --max-credits %.2f" % (total, a.max_credits))
    if sub + reg - total < floor and not a.allow_low_budget:
        problems.append("this would leave under 20%% of the Rodin budget (%.1f of %.0f). Ask the user, then "
                        "--allow-low-budget" % (floor, a.budget))
    if problems and not a.dry_run:
        die("Refusing: " + "; ".join(problems) + ".")
    for p in problems:
        print("  WOULD REFUSE: " + p)
    return total


def log_job(entry):
    os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
    with open(LOG_PATH, "a", encoding="utf-8") as f:
        f.write(json.dumps(entry, ensure_ascii=False) + "\n")


def ledger_row(step, place, prompt, cost, left):
    """One row for DEVLOG.md's "Generation ledger" table. Date is ET (UTC-5 in November)."""
    et = dt.datetime.now(dt.timezone.utc) - dt.timedelta(hours=5)
    cell = lambda s: str(s).replace("|", "/").replace("\n", " ")
    return "| %s | Hyper3D Rodin (%s) | %s | %s | %s credits | %s credits | undecided |" % (
        et.strftime("%Y-%m-%d %H:%M"), step, cell(place), cell(prompt), cost, left)


def append_ledger(row):
    """Add the row at the end of the ledger table. Returns False (and leaves the file alone) if the
    table is not where it is expected."""
    try:
        with open(DEVLOG_PATH, encoding="utf-8", newline="") as f:
            text = f.read()
    except OSError:
        return False
    nl = "\r\n" if "\r\n" in text else "\n"
    lines = text.split(nl)
    start = next((i for i, l in enumerate(lines) if l.startswith(LEDGER_HEADING)), None)
    if start is None:
        return False
    last = None
    for i in range(start + 1, len(lines)):
        if lines[i].startswith("## "):
            break
        if lines[i].startswith("|"):
            last = i
    if last is None:
        return False
    lines.insert(last + 1, row)
    with open(DEVLOG_PATH, "w", encoding="utf-8", newline="") as f:
        f.write(nl.join(lines))
    return True


def record(step, a, gen_id, prompt, est, before, extra=None):
    """Log one paid step. Called right after the id exists, before any waiting."""
    after = balance()
    spent = round((before[0] + before[1]) - (after[0] + after[1]), 3)
    left = round(after[0] + after[1], 1)
    entry = {"time": dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds"), "tool": "hyper3d-rodin",
             "step": step, "generation_id": gen_id, "name": a.name, "place": a.place, "prompt": prompt,
             "estimated_credits": est, "measured_credits": spent, "credits_left": left}
    entry.update(extra or {})
    log_job(entry)
    # Credits may be frozen first and taken on completion, so show both figures.
    cost = "%s (est. %s)" % (spent, est) if spent != est else str(est)
    row = ledger_row(step, a.place, prompt, cost, left)
    if not append_ledger(row):
        print("Could not find the ledger table in DEVLOG.md. Add this row by hand:\n" + row)
    print("  logged: %s cost %s, %s credits left" % (step, cost, left), flush=True)
    return after


def wait(gen_id, timeout_s):
    """Poll until the job ends. Returns the final status object; dies with a resume hint otherwise."""
    st = hyper3d(["poll", gen_id, "--timeout", str(timeout_s)], timeout=timeout_s + 90)
    s = st.get("status")
    stage = st.get("stage") or {}
    print("  status: %s %s" % (s, ("(%s %s/%s)" % (stage.get("name"), stage.get("current"), stage.get("total"))) if stage else ""), flush=True)
    if s == "completed":
        return st
    if s == "failed":
        die("Job %s FAILED. Nothing is retried. Look at it on hyper3d.ai before spending again." % gen_id)
    die("Job %s is still '%s' after %ds. It keeps running; do not resubmit.\n"
        "Later: python tools/gen_character.py fetch %s --name <name>   (or `rig` if it was the model step)"
        % (gen_id, s, timeout_s, gen_id))


def download(gen_id, out_dir, prefix):
    """Save every file of a finished job. Signed URLs are used once and never written to disk."""
    res = hyper3d(["result", gen_id])
    os.makedirs(out_dir, exist_ok=True)
    saved = []
    for i, f in enumerate(res.get("files") or []):
        name = os.path.basename(f.get("name") or "") or "file%02d" % i
        path = os.path.join(out_dir, "%s_%s" % (prefix, re.sub(r"[^A-Za-z0-9._-]+", "_", name)))
        req = urllib.request.Request(f["url"], headers={"User-Agent": "gen_character"})
        with urllib.request.urlopen(req, timeout=300) as r, open(path, "wb") as fh:
            shutil.copyfileobj(r, fh)
        saved.append({"path": os.path.relpath(path, out_dir), "role": f.get("role"), "bytes": os.path.getsize(path)})
        print("  saved %s (%s, %.1f MB)" % (path, f.get("role"), os.path.getsize(path) / 1e6))
    return res.get("display_url"), saved


def write_job(out_dir, job):
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "job.json"), "w", encoding="utf-8") as f:
        json.dump(job, f, indent=2, ensure_ascii=False)


def settings(a, keys):
    return {k: getattr(a, k) for k in keys if getattr(a, k, None) is not None}


GEN_KEYS = ["tier", "mesh_mode", "format", "quality"]
RIG_KEYS = ["bone_template", "skinning", "rig_format"]


def cmd_make(a):
    gen_cost = COSTS["generate"][a.tier]
    steps = [("generate", gen_cost)] + ([] if a.no_rig else [("rigging", COSTS["rigging"])])
    out_dir = out_dir_for(a)
    g_args = generate_args(a)
    r_args = rigging_args(a, "<generation-id>")
    if a.dry_run:
        print("DRY RUN: nothing is sent, nothing is spent.\n\nCalls, in order:")
        print("  1. %s --output json          PAID" % shown(g_args))
        print("  2. hyper3d poll <generation-id> --timeout %d --output json" % a.timeout)
        if not a.no_rig:
            print("  3. %s --output json          PAID" % shown(r_args))
            print("  4. hyper3d poll <rig-id> --timeout %d --output json" % a.timeout)
        print("  %d. hyper3d result <id> --output json   then download each file" % (3 if a.no_rig else 5))
        print("\nCost (from the research digest; the CLI prints no prices, the first real run measures it):")
        have = balance() if not a.offline else (0.0, 0.0)
        check_spend(steps, a, have if not a.offline else (a.budget, 0.0))
        print("\nFiles would go to: %s" % out_dir)
        print("Place in the game: %s" % (a.place or "MISSING: a real run needs --place"))
        before_start = dt.datetime.now(dt.timezone.utc) < JAM_START_UTC
        print("A real run right now would be %s." % ("REFUSED (before the contest period)" if before_start else "allowed"))
        return
    jam_guard()
    if not a.place:
        die("Refusing: --place is required. Every paid call needs a named place in the game first (spend rules).")
    before = balance()
    print("Plan:")
    check_spend(steps, a, before)

    job = {"name": a.name, "place": a.place, "prompt": a.prompt, "generate": settings(a, GEN_KEYS),
           "rigging": None if a.no_rig else settings(a, RIG_KEYS), "tool": "Hyper3D Rodin Gen-2.5 via hyper3d CLI"}
    sub = hyper3d(g_args, timeout=180)
    gen_id = sub.get("generation_id")
    print("Submitted model. generation_id: %s" % gen_id, flush=True)
    job["generation_id"] = gen_id
    write_job(out_dir, job)
    before = record("generate", a, gen_id, a.prompt, gen_cost, before, {"settings": job["generate"], "out_dir": os.path.relpath(out_dir, REPO)})
    wait(gen_id, a.timeout)
    job["model_url"], job["model_files"] = download(gen_id, out_dir, "model")
    write_job(out_dir, job)
    if a.no_rig:
        print("Done (no rig). Files in %s" % out_dir)
        return
    rig_and_fetch(a, gen_id, out_dir, job, before)


def rig_and_fetch(a, source, out_dir, job, before):
    r_args = rigging_args(a, source)
    sub = hyper3d(r_args, timeout=300)
    rig_id = sub.get("generation_id")
    print("Submitted rig. generation_id: %s" % rig_id, flush=True)
    job["rig_generation_id"] = rig_id
    write_job(out_dir, job)
    record("rigging", a, rig_id, job.get("prompt") or "(rig of %s)" % (source if isinstance(source, str) else source[1]),
           COSTS["rigging"], before, {"settings": job["rigging"], "out_dir": os.path.relpath(out_dir, REPO)})
    wait(rig_id, a.timeout)
    job["rig_url"], job["rig_files"] = download(rig_id, out_dir, "rigged")
    write_job(out_dir, job)
    print("Done. Files in %s" % out_dir)
    print("Next: import the rigged file into Unreal and check the skeleton (bone count, bone scale 1).")


def cmd_rig(a):
    if bool(a.generation_id) == bool(a.model):
        die("Give a generation id or --model <file>, not both.")
    source = ("--model", os.path.abspath(a.model)) if a.model else a.generation_id
    steps = [("rigging", COSTS["rigging"])]
    out_dir = out_dir_for(a)
    if a.dry_run:
        print("DRY RUN: nothing is sent.\n  1. %s --output json          PAID" % shown(rigging_args(a, source)))
        print("  2. hyper3d poll <rig-id> --timeout %d --output json\n  3. hyper3d result <rig-id> --output json" % a.timeout)
        check_spend(steps, a, balance())
        return
    jam_guard()
    if not a.place:
        die("Refusing: --place is required (spend rules).")
    before = balance()
    check_spend(steps, a, before)
    job = {"name": a.name, "place": a.place, "prompt": a.prompt, "source": a.model or a.generation_id,
           "rigging": settings(a, RIG_KEYS), "tool": "Hyper3D Rodin rigging via hyper3d CLI"}
    rig_and_fetch(a, source, out_dir, job, before)


def cmd_fetch(a):
    st = hyper3d(["status", a.generation_id])
    if st.get("status") != "completed":
        die("Job is '%s', not finished." % st.get("status"))
    out_dir = out_dir_for(a)
    url, files = download(a.generation_id, out_dir, a.prefix)
    write_job(out_dir, {"name": a.name, "generation_id": a.generation_id, "url": url, "files": files, "fetched_only": True})
    print("Done. Files in %s" % out_dir)


def cmd_balance(a):
    sub, reg = balance()
    print("Hyper3D credits: %.1f subscription + %.1f regular = %.1f" % (sub, reg, sub + reg))


def add_spend_flags(s):
    s.add_argument("--place", help="where in the game this goes (required for a real run)")
    s.add_argument("--max-credits", type=float, default=1.5, help="refuse if the estimate is higher (default 1.5)")
    s.add_argument("--budget", type=float, default=208.0, help="Rodin budget; the floor is 20%% of it (default 208)")
    s.add_argument("--allow-low-budget", action="store_true", help="only after the user said yes")
    s.add_argument("--dry-run", action="store_true", help="print the calls and the cost; send nothing")
    s.add_argument("--timeout", type=int, default=900, help="seconds to wait for each job (default 900)")
    s.add_argument("--out", help="output folder (default generated/rodin/<time>_<name>)")


def add_rig_flags(s):
    s.add_argument("--bone-template", default="human_UE", choices=BONE_TEMPLATES, help="human_UE = Unreal skeleton (default)")
    s.add_argument("--skinning", default="shell", choices=["shell", "core"])
    s.add_argument("--rig-format", default="fbx", choices=["fbx", "glb", "usdz"], help="rigged export (default fbx)")


def main():
    p = argparse.ArgumentParser(description="Prompt to rigged Unreal humanoid via Hyper3D Rodin, with spend rails.")
    sub = p.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("make", help="generate a model from text, rig it, download both")
    s.add_argument("--prompt", required=True)
    s.add_argument("--name", required=True, help="short name for the folder, e.g. suit_man")
    s.add_argument("--tier", default="Gen-2.5-Medium", choices=TIERS)
    s.add_argument("--mesh-mode", default="Quad", choices=["Quad", "Raw"], help="Quad (default, ~18k faces) suits skinning")
    s.add_argument("--quality", type=int, help="target face count (Quad 1,000-50,000; Raw 500-1,000,000)")
    s.add_argument("--format", default="glb", choices=["glb", "fbx", "obj", "usdz", "stl"], help="unrigged model format")
    s.add_argument("--no-rig", action="store_true", help="stop after the model")
    s.add_argument("--offline", action="store_true", help="with --dry-run: do not even read the balance")
    add_rig_flags(s)
    add_spend_flags(s)
    s.set_defaults(fn=cmd_make)

    s = sub.add_parser("rig", help="rig an existing generation or a local model file")
    s.add_argument("generation_id", nargs="?")
    s.add_argument("--model", help="local GLB/FBX/OBJ to rig instead of a generation id")
    s.add_argument("--name", required=True)
    s.add_argument("--prompt", help="the prompt the model came from, for the log")
    add_rig_flags(s)
    add_spend_flags(s)
    s.set_defaults(fn=cmd_rig)

    s = sub.add_parser("fetch", help="download a finished job (free)")
    s.add_argument("generation_id")
    s.add_argument("--name", required=True)
    s.add_argument("--prefix", default="rigged", help="file name prefix (default rigged)")
    s.add_argument("--out")
    s.set_defaults(fn=cmd_fetch)

    s = sub.add_parser("balance", help="credits left (free)")
    s.set_defaults(fn=cmd_balance)

    a = p.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
