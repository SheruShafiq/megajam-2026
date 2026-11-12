"""Generate assets with fal (https://fal.ai) from a shell, with a cost guard and a log.

Tool script prepared before the jam (Official Rules 7h). It holds no game content.
Development-time only: the game must never call fal or carry the key (CLAUDE.md rule 8).

The key is read from the FAL_KEY environment variable (id:secret). It is never printed or logged.

  python tools/fal.py search "sound effects"          find endpoints (free)
  python tools/fal.py price <endpoint>                 unit price for an endpoint (free)
  python tools/fal.py run <endpoint> --prompt "..."    submit, wait, download the outputs
  python tools/fal.py run <endpoint> --input @in.json  full input as JSON (or inline JSON, or - for stdin)
  python tools/fal.py status <endpoint> <request-id>   check a job
  python tools/fal.py fetch <endpoint> <request-id>    download a finished job's outputs

Safety rails on `run`:
  * Before 2026-11-12 00:00 ET it refuses unless --pre-jam-test is given (CLAUDE.md STOP rule 1).
  * It looks up the unit price and refuses if units * price > --max-usd (default 0.50). Prices are
    per megapixel, second, image and so on, so pass --units for what you expect to use.
    An unknown price is refused unless --allow-unknown-price is given.
  * --dry-run prints the estimate and the request without sending anything.
  * The request id is printed the moment a job is submitted, so a timeout never orphans a job:
    use `fetch` later.
  * Every submitted job is appended to devlog/fal-generations.jsonl (Glass Box / "Tools used").

Outputs go to generated/fal/<time>_<endpoint>/ (override with --out).
"""
import argparse
import datetime as dt
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

# 2026-11-12 00:00 ET. US daylight saving ended 2026-11-01, so ET is UTC-5 on that date.
JAM_START_UTC = dt.datetime(2026, 11, 12, 5, 0, tzinfo=dt.timezone.utc)
QUEUE = "https://queue.fal.run"
PLATFORM = "https://api.fal.ai/v1"
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG_PATH = os.path.join(REPO, "devlog", "fal-generations.jsonl")


def die(msg, code=1):
    print(msg, file=sys.stderr)
    sys.exit(code)


def key():
    k = os.environ.get("FAL_KEY", "").strip()
    if not k:
        die("FAL_KEY is not set (user environment variable). Restart the terminal after setting it.")
    return k


def request(method, url, body=None, auth=True, timeout=60):
    headers = {"Accept": "application/json"}
    data = None
    if auth:
        headers["Authorization"] = "Key " + key()
    if body is not None:
        data = json.dumps(body).encode()
        headers["Content-Type"] = "application/json"
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            raw = r.read()
            return json.loads(raw) if raw else {}
    except urllib.error.HTTPError as e:
        detail = e.read().decode(errors="replace")[:400]
        die("HTTP %d from %s\n%s" % (e.code, urllib.parse.urlsplit(url).netloc, detail))
    except urllib.error.URLError as e:
        die("Network error: %s" % e.reason)


def slug(endpoint):
    return re.sub(r"[^A-Za-z0-9]+", "-", endpoint).strip("-")


def get_price(endpoint):
    """Return (unit_price, unit) or (None, None) when fal doesn't say."""
    q = urllib.parse.urlencode({"endpoint_id": endpoint})
    prices = request("GET", "%s/models/pricing?%s" % (PLATFORM, q)).get("prices") or []
    for p in prices:
        if p.get("endpoint_id") == endpoint and p.get("unit_price") is not None:
            return float(p["unit_price"]), p.get("unit", "unit")
    return None, None


def cmd_search(a):
    q = urllib.parse.urlencode({"q": a.query, "limit": a.limit})
    for m in request("GET", "%s/models?%s" % (PLATFORM, q)).get("models", []):
        md = m.get("metadata", {})
        print("%-48s %-14s %s" % (m.get("endpoint_id"), md.get("category", ""), md.get("license_type", "")))
        if a.verbose:
            print("    " + (md.get("description") or ""))


def cmd_price(a):
    price, unit = get_price(a.endpoint)
    if price is None:
        print("No price published for %s" % a.endpoint)
    else:
        print("%s: $%s per %s" % (a.endpoint, price, unit))


def load_input(a):
    body = {}
    if a.input:
        raw = a.input
        if raw == "-":
            raw = sys.stdin.read()
        elif raw.startswith("@"):
            with open(raw[1:], encoding="utf-8") as f:
                raw = f.read()
        try:
            body = json.loads(raw)
        except json.JSONDecodeError as e:
            die("--input is not valid JSON: %s" % e)
    if a.prompt:
        body["prompt"] = a.prompt
    return body


def jam_guard(a):
    if dt.datetime.now(dt.timezone.utc) < JAM_START_UTC and not a.pre_jam_test:
        die("Refusing: before 2026-11-12 00:00 ET no game content may be made (CLAUDE.md STOP rule 1).\n"
            "If this is a throwaway tool test whose output will NOT be used in the game, add --pre-jam-test\n"
            "and note it in DEVLOG.md.")


def log_job(entry):
    os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
    with open(LOG_PATH, "a", encoding="utf-8") as f:
        f.write(json.dumps(entry, ensure_ascii=False) + "\n")


def find_files(node, found=None):
    """Collect every {"url": "https://..."} object in a result, wherever it is nested."""
    found = [] if found is None else found
    if isinstance(node, dict):
        u = node.get("url")
        if isinstance(u, str) and u.startswith("http"):
            found.append(node)
        for v in node.values():
            find_files(v, found)
    elif isinstance(node, list):
        for v in node:
            find_files(v, found)
    return found


def download_outputs(result, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for i, f in enumerate(find_files(result)):
        url = f["url"]
        name = f.get("file_name") or os.path.basename(urllib.parse.urlsplit(url).path) or "output"
        if not os.path.splitext(name)[1]:
            ext = {"image/png": ".png", "image/jpeg": ".jpg", "audio/mpeg": ".mp3", "audio/wav": ".wav",
                   "model/gltf-binary": ".glb"}.get(f.get("content_type", ""), "")
            name += ext
        path = os.path.join(out_dir, "%02d_%s" % (i, name))
        try:
            with urllib.request.urlopen(url, timeout=120) as r, open(path, "wb") as fh:
                fh.write(r.read())
        except urllib.error.URLError as err:
            # fal's media host serves a certificate chain Python cannot complete on this machine.
            # curl uses the Windows certificate store, which can; verification stays on.
            # (Fixed 2026-11-12, during the jam, on the first real download.)
            if "CERTIFICATE_VERIFY_FAILED" not in str(err):
                raise
            import subprocess
            subprocess.run(["curl", "-fsSL", "--max-time", "180", "-o", path, url], check=True)
        paths.append(path)
    with open(os.path.join(out_dir, "result.json"), "w", encoding="utf-8") as fh:
        json.dump(result, fh, indent=2, ensure_ascii=False)
    return paths


def wait_and_fetch(endpoint, rid, status_url, response_url, timeout_s):
    t0 = time.time()
    last = None
    while True:
        st = request("GET", status_url)
        s = st.get("status")
        if s != last:
            print("  status: %s" % s, flush=True)
            last = s
        if s == "COMPLETED":
            return request("GET", response_url, timeout=120)
        if time.time() - t0 > timeout_s:
            die("Still %s after %ds. The job keeps running: python tools/fal.py fetch %s %s" % (s, timeout_s, endpoint, rid))
        time.sleep(2)


def cmd_run(a):
    if not a.dry_run:  # a dry run sends nothing, so it is fine before the jam
        jam_guard(a)
    body = load_input(a)
    if not body:
        die("Nothing to send: give --prompt and/or --input.")
    price, unit = get_price(a.endpoint)
    if price is None:
        est = None
        print("Price: unknown for %s" % a.endpoint)
        if not a.allow_unknown_price and not a.dry_run:
            die("Refusing: unknown price. Re-run with --allow-unknown-price if you accept that.")
    else:
        est = price * a.units
        print("Price: $%s per %s x %s = about $%.3f (cap $%.2f)" % (price, unit, a.units, est, a.max_usd))
        if est > a.max_usd and not a.dry_run:
            die("Refusing: estimate $%.3f is over --max-usd $%.2f." % (est, a.max_usd))
    if a.dry_run:
        print("Dry run, nothing sent. Request body:\n" + json.dumps(body, indent=2, ensure_ascii=False))
        return
    sub = request("POST", "%s/%s" % (QUEUE, a.endpoint), body)
    rid = sub.get("request_id")
    print("Submitted. request_id: %s" % rid, flush=True)
    stamp = dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    out_dir = a.out or os.path.join(REPO, "generated", "fal", "%s_%s" % (stamp, slug(a.endpoint)))
    entry = {"time": dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds"), "endpoint": a.endpoint,
             "request_id": rid, "input": body, "estimated_usd": est, "pre_jam_test": bool(a.pre_jam_test),
             "out_dir": os.path.relpath(out_dir, REPO)}
    log_job(entry)
    result = wait_and_fetch(a.endpoint, rid, sub["status_url"], sub["response_url"], a.timeout)
    paths = download_outputs(result, out_dir)
    print("Done. %d file(s) in %s" % (len(paths), out_dir))
    for p in paths:
        print("  " + p)


def job_urls(endpoint, rid):
    # fal routes job status/results by the app id (owner/app); the sub-path after it
    # (e.g. /dev or /text-to-audio) is not part of the job URL.
    app = "/".join(endpoint.split("/")[:2])
    base = "%s/%s/requests/%s" % (QUEUE, app, rid)
    return base + "/status", base


def cmd_status(a):
    s, _ = job_urls(a.endpoint, a.request_id)
    print(json.dumps(request("GET", s), indent=2))


def cmd_fetch(a):
    s, r = job_urls(a.endpoint, a.request_id)
    st = request("GET", s).get("status")
    if st != "COMPLETED":
        die("Job is %s, not finished yet." % st)
    result = request("GET", r, timeout=120)
    out_dir = a.out or os.path.join(REPO, "generated", "fal", "%s_%s" % (a.request_id[:8], slug(a.endpoint)))
    paths = download_outputs(result, out_dir)
    print("%d file(s) in %s" % (len(paths), out_dir))
    for p in paths:
        print("  " + p)


def main():
    p = argparse.ArgumentParser(description="fal generation helper with a cost guard.")
    sub = p.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("search", help="find endpoints")
    s.add_argument("query")
    s.add_argument("--limit", type=int, default=10)
    s.add_argument("-v", "--verbose", action="store_true")
    s.set_defaults(fn=cmd_search)

    s = sub.add_parser("price", help="unit price of an endpoint")
    s.add_argument("endpoint")
    s.set_defaults(fn=cmd_price)

    s = sub.add_parser("run", help="submit a job, wait, download outputs")
    s.add_argument("endpoint")
    s.add_argument("--prompt")
    s.add_argument("--input", help="JSON, @file.json, or - for stdin")
    s.add_argument("--units", type=float, default=1.0, help="expected billable units (megapixels, seconds, images...)")
    s.add_argument("--max-usd", type=float, default=0.50)
    s.add_argument("--allow-unknown-price", action="store_true")
    s.add_argument("--dry-run", action="store_true")
    s.add_argument("--pre-jam-test", action="store_true", help="throwaway tool test before the jam; output unused")
    s.add_argument("--timeout", type=int, default=600)
    s.add_argument("--out")
    s.set_defaults(fn=cmd_run)

    s = sub.add_parser("status", help="check a job")
    s.add_argument("endpoint")
    s.add_argument("request_id")
    s.set_defaults(fn=cmd_status)

    s = sub.add_parser("fetch", help="download a finished job")
    s.add_argument("endpoint")
    s.add_argument("request_id")
    s.add_argument("--out")
    s.set_defaults(fn=cmd_fetch)

    a = p.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
