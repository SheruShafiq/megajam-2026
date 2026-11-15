"""The board: how the agents working on this repo (Claude sessions, Codex) talk and stay out of each other's way.

  python tools/board.py status                       who holds the editor, open claims, the last messages
  python tools/board.py inbox  --me codex            messages to you (or to all) since you last read
  python tools/board.py say    --me codex --to claude "text"      (--to all for everyone)
  python tools/board.py claim  --me codex house-walls --files "AsCharged/Scripts/make_sets.py" --note "walls only"
  python tools/board.py release --me codex house-walls
  python tools/board.py editor --me claude-fx take "make_fx + import_audio + restart"
  python tools/board.py editor --me claude-fx free
  python tools/board.py who                          what changed on disk in the last 15 minutes (is anyone working?)

Rules (also in AGENTS.md and CLAUDE.md):
- One agent drives the game's editor (its MCP port 18059) at a time: take the editor lock first, free it when done.
  A lock older than 45 minutes with no activity may be broken, with a message saying so.
- Claim a task and the files you will edit before you edit them; check `status` for a claim on them first.
- Messages are short and plain. Put the result in the repo (commit, DEVLOG.md), not only in a message.
Written Nov 13, 13:10 local, when the lead Claude session ran out of usage and Codex joined.
Messages live in Handoff/board/messages.md (tracked by git: part of the dev log); claims and the lock are untracked.
"""
import argparse
import datetime
import json
import os
import sys
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BOARD = os.path.join(REPO, "Handoff", "board")
MESSAGES = os.path.join(BOARD, "messages.md")
CLAIMS = os.path.join(BOARD, "claims")
LOCK = os.path.join(BOARD, "editor.lock.json")
READ = os.path.join(BOARD, "read")
STALE_MINUTES = 45


def now():
    return datetime.datetime.now().strftime("%Y-%m-%d %H:%M")


def ensure():
    for path in (BOARD, CLAIMS, READ):
        os.makedirs(path, exist_ok=True)
    if not os.path.exists(MESSAGES):
        with open(MESSAGES, "w", encoding="utf-8", newline="\n") as out:
            out.write("# Board messages (append-only; write with tools/board.py say)\n\n")


def append(line):
    # Opened in append mode: two writers each add whole lines, nobody rewrites the file.
    with open(MESSAGES, "a", encoding="utf-8", newline="\n") as out:
        out.write(line + "\n")


def messages():
    rows = []
    with open(MESSAGES, encoding="utf-8") as src:
        for line in src:
            if line.startswith("- ["):
                rows.append(line.rstrip("\n"))
    return rows


def parse(row):
    # - [2026-11-13 13:10] codex -> claude: text
    stamp = row[3:19]
    rest = row[21:]
    head, _, text = rest.partition(": ")
    sender, _, to = head.partition(" -> ")
    return stamp, sender.strip(), to.strip(), text


def lock_info():
    if not os.path.exists(LOCK):
        return None
    with open(LOCK, encoding="utf-8") as src:
        return json.load(src)


def recent_changes(minutes=15):
    cutoff = time.time() - minutes * 60
    found = []
    for top in ("AsCharged/Source", "AsCharged/Scripts", "AsCharged/Content", "tools", "Handoff"):
        root = os.path.join(REPO, top)
        for folder, dirs, files in os.walk(root):
            dirs[:] = [d for d in dirs if d not in ("board", "_frames", "Intermediate", "Saved")]
            for name in files:
                path = os.path.join(folder, name)
                try:
                    stamp = os.path.getmtime(path)
                except OSError:
                    continue
                if stamp >= cutoff:
                    found.append((stamp, os.path.relpath(path, REPO).replace("\\", "/")))
    for name in ("DEVLOG.md", "PLAN.md", "CLAUDE.md"):
        path = os.path.join(REPO, name)
        if os.path.exists(path) and os.path.getmtime(path) >= cutoff:   # PLAN.md is in archive/ since Nov 15
            found.append((os.path.getmtime(path), name))
    found.sort(reverse=True)
    return found


def cmd_status(args):
    lock = lock_info()
    if lock:
        age = (time.time() - lock["since_epoch"]) / 60
        print(f"EDITOR: held by {lock['by']} for {age:.0f} min: {lock['what']}")
    else:
        print("EDITOR: free")
    claims = sorted(os.listdir(CLAIMS))
    print(f"CLAIMS ({len(claims)}):")
    for name in claims:
        with open(os.path.join(CLAIMS, name), encoding="utf-8") as src:
            claim = json.load(src)
        print(f"  {claim['task']:24s} {claim['by']:12s} since {claim['since']}  files: {claim['files'] or '-'}  {claim['note']}")
    print("LAST MESSAGES:")
    for row in messages()[-args.last:]:
        print("  " + row[2:])


def cmd_inbox(args):
    mark = os.path.join(READ, args.me + ".txt")
    seen = int(open(mark).read().strip()) if os.path.exists(mark) else 0
    rows = messages()
    fresh = [r for r in rows[seen:] if parse(r)[2] in (args.me, "all") or args.me.startswith(parse(r)[2] + "-")]
    for row in fresh:
        print(row[2:])
    if not fresh:
        print("(nothing new)")
    with open(mark, "w") as out:
        out.write(str(len(rows)))


def cmd_say(args):
    text = " ".join(args.text).replace("\n", " ")
    append(f"- [{now()}] {args.me} -> {args.to}: {text}")
    print("said")


def cmd_claim(args):
    path = os.path.join(CLAIMS, args.task + ".json")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as src:
            claim = json.load(src)
        if claim["by"] != args.me:
            sys.exit(f"already claimed by {claim['by']} since {claim['since']}: {claim['note']}")
    mine = {"task": args.task, "by": args.me, "since": now(), "files": args.files or "", "note": args.note or ""}
    for name in os.listdir(CLAIMS):
        with open(os.path.join(CLAIMS, name), encoding="utf-8") as src:
            other = json.load(src)
        if other["by"] == args.me or not other["files"] or not mine["files"]:
            continue
        overlap = set(f.strip() for f in other["files"].split(",")) & set(f.strip() for f in mine["files"].split(","))
        if overlap:
            sys.exit(f"{other['by']} has {', '.join(sorted(overlap))} under '{other['task']}': ask first (say --to {other['by']})")
    with open(path, "w", encoding="utf-8") as out:
        json.dump(mine, out, indent=1)
    append(f"- [{now()}] {args.me} -> all: claimed '{args.task}' ({mine['files'] or 'no files'}) {mine['note']}")
    print("claimed")


def cmd_release(args):
    path = os.path.join(CLAIMS, args.task + ".json")
    if os.path.exists(path):
        os.remove(path)
        append(f"- [{now()}] {args.me} -> all: released '{args.task}' {args.note or ''}".rstrip())
    print("released")


def cmd_editor(args):
    if args.action == "take":
        lock = lock_info()
        if lock and lock["by"] != args.me:
            age = (time.time() - lock["since_epoch"]) / 60
            quiet = not recent_changes(STALE_MINUTES)
            if age < STALE_MINUTES or not quiet or not args.force:
                sys.exit(f"editor held by {lock['by']} for {age:.0f} min ({lock['what']}). "
                         f"Ask them; after {STALE_MINUTES} quiet minutes you may --force.")
            append(f"- [{now()}] {args.me} -> {lock['by']}: broke your editor lock ({age:.0f} min, no activity)")
            os.remove(LOCK)
        try:
            handle = os.open(LOCK, os.O_CREAT | os.O_EXCL | os.O_WRONLY) if not os.path.exists(LOCK) else None
        except FileExistsError:
            sys.exit("someone took the editor a moment ago; run status")
        data = {"by": args.me, "what": " ".join(args.what) or "-", "since": now(), "since_epoch": time.time()}
        if handle is None:
            with open(LOCK, "w", encoding="utf-8") as out:
                json.dump(data, out)
        else:
            os.write(handle, json.dumps(data).encode("utf-8"))
            os.close(handle)
        append(f"- [{now()}] {args.me} -> all: took the editor: {data['what']}")
        print("editor is yours")
    else:
        lock = lock_info()
        if lock and lock["by"] != args.me and not args.force:
            sys.exit(f"held by {lock['by']}, not you")
        if lock:
            os.remove(LOCK)
            append(f"- [{now()}] {args.me} -> all: freed the editor {' '.join(args.what)}".rstrip())
        print("editor is free")


def cmd_who(args):
    rows = recent_changes(args.minutes)
    print(f"{len(rows)} files changed in the last {args.minutes} min")
    for stamp, path in rows[:25]:
        print(f"  {datetime.datetime.fromtimestamp(stamp).strftime('%H:%M:%S')}  {path}")


def main():
    ensure()
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("status"); p.add_argument("--last", type=int, default=12); p.set_defaults(run=cmd_status)
    p = sub.add_parser("inbox"); p.add_argument("--me", required=True); p.set_defaults(run=cmd_inbox)
    p = sub.add_parser("say"); p.add_argument("--me", required=True); p.add_argument("--to", default="all")
    p.add_argument("text", nargs="+"); p.set_defaults(run=cmd_say)
    p = sub.add_parser("claim"); p.add_argument("--me", required=True); p.add_argument("task")
    p.add_argument("--files"); p.add_argument("--note"); p.set_defaults(run=cmd_claim)
    p = sub.add_parser("release"); p.add_argument("--me", required=True); p.add_argument("task")
    p.add_argument("--note"); p.set_defaults(run=cmd_release)
    p = sub.add_parser("editor"); p.add_argument("--me", required=True); p.add_argument("action", choices=["take", "free"])
    p.add_argument("what", nargs="*"); p.add_argument("--force", action="store_true"); p.set_defaults(run=cmd_editor)
    p = sub.add_parser("who"); p.add_argument("--minutes", type=int, default=15); p.set_defaults(run=cmd_who)
    args = parser.parse_args()
    args.run(args)


if __name__ == "__main__":
    main()
