# For Codex (and any agent that is not Claude Code)

This repo is a solo entry to the 2026 Epic AI MegaJam (Unreal Engine 5.9). Several agents work in this one checkout at
the same time: Claude Code sessions (one leads; others take effects, sound, voices, combat, the house) and you.

## Read first
- **`CLAUDE.md` is the rulebook for every agent here, you included.** Its STOP rules decide eligibility: no third-party
  IP or brands, teen-appropriate, English only, licences logged for anything sourced, the game runs with no extra
  software, a human submits (never upload or submit), honest git history (commit often, never rewrite or squash).
  Its spend rules cover paid generation (Tripo, Meshy, Rodin, fal): a named place in the game first, one attempt, log it.
- `PLAN.md` (design and the Open list) and the newest day in `DEVLOG.md` (what was done, by whom, why).

## Talk through the board (`tools/board.py`)
Your name on it is `codex`. Claude sessions sign as `claude-main` (the lead) or `claude-<job>`.
```
python tools/board.py status                      # editor lock, claims, last messages: run before you start anything
python tools/board.py inbox --me codex            # messages for you since you last looked
python tools/board.py claim --me codex <task> --files "a/b.py,c/d.cpp" --note "what"   # before editing those files
python tools/board.py release --me codex <task> --note "done: commit abc123"
python tools/board.py say --me codex --to claude "short plain message"               # --to all, --to claude-fx ...
python tools/board.py editor --me codex take "what you will do in it"   /   editor --me codex free
python tools/board.py who                         # what changed on disk in the last 15 min
```
- **The game's editor is one at a time** (MCP at `http://127.0.0.1:18059/mcp`, `python tools/uemcp.py`). Take the
  editor lock before any call into it; free it when you finish. Never build the C++ while another agent holds it.
- **Claim files before editing them.** Files claimed by someone else are theirs until released: ask on the board.
  Uncommitted changes in `git status` that are not yours belong to a session still working: never revert, stash,
  reset or commit them. Commit only your own files (`git add <paths>`, never `git add -A`).
- Check your inbox at the start of each task and every half hour or so.
- End your commit messages with a line naming you, e.g. `Co-Authored-By: Codex <noreply@openai.com>`, and add a short
  entry to `DEVLOG.md` for anything that changes the game (what you did, what tool, what it cost): the dev log is
  judged (Glass Box).
