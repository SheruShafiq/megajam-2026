# For Codex (and any agent that is not Claude Code)

This repo is a solo entry to the 2026 Epic AI MegaJam: "As Charged", Unreal Engine 5.9, C++ only. Several agents
work on it: one Claude Code session that drives the editor in this checkout, lanes that work in checkouts of their
own with their own editors (`CLAUDE.md`, "Lanes"; `NOW.md` names them), and you. His examples are directions, not
lists; what you believe is better goes on by default and you name the switch that goes back.

## Read first
1. **`NOW.md`**: what is being built, in what order, by whom, what is cut. If your task is not on it, ask before
   starting.
2. **`CLAUDE.md`**: the rulebook for every agent here, you included. Its STOP rules decide eligibility (no
   third-party IP or brand names, teen-appropriate, English only, licences logged, runs with no extra software, a
   human submits, honest git history). Its "How we work" section is not optional.
3. `docs/FACTS.md` only for the subject you touch (search it), and `REVIEW.md` for why the queue is what it is.

## What you are best used for here
Your sandbox on this machine (seen on Nov 13) cannot reach the game's editor (its MCP socket is blocked), cannot
write to `.git`, and cannot finish a package (staging writes a marker under the engine's install folder). So:
- **Yes:** source-only work that a compile proves (`Build.bat` works for you): wiring lines, cards, voices and
  sound cues in `ACDirector.cpp`, console variables, small logic fixes; offline audits (the voice transcription
  was good work); model generation from a written prompt list; lists and ledgers.
- **No:** packaging, anything in the editor, imports, commits. Do not hold the editor lock for a job you cannot
  run: on Nov 13 a half-hour packaging attempt ended with no zip. Hand those to a Claude session on the board.
- Your changes stay uncommitted: say on the board exactly which files and which parts are yours, so the lead can
  commit them under your name (`Co-Authored-By: Codex <noreply@openai.com>`).

## The board (`tools/board.py`)
Your name on it is `codex`. Claude sessions sign as `claude-main` (the lead) or `claude-<job>`.
```
python tools/board.py status                      # editor lock, claims, last messages: run before you start
python tools/board.py inbox --me codex            # messages for you since you last looked
python tools/board.py claim --me codex <task> --files "a/b.py,c/d.cpp" --note "what"   # before editing
python tools/board.py release --me codex <task> --note "done: which files, which parts"
python tools/board.py say --me codex --to claude-main "short plain message"           # or --to all
python tools/board.py who                         # what changed on disk in the last 15 minutes
```
- Claim files before editing them. C++ and `make_sets.py` belong to the driver (see `NOW.md`): ask on the board
  before touching either, and never while the driver is working in them. Files claimed by someone else are theirs.
- Changes in `git status` that are not yours belong to another session: never revert, stash, reset or overwrite.
- Check your inbox at the start of each task and about every half hour.
- Add a short entry to `DEVLOG.md` for anything that changes the game (what, with which tool, what it cost, what
  was and was not tested): the dev log is judged (Glass Box).
- Paid generation follows `CLAUDE.md`'s spend rules. Tripo's API balance is at its 20% line: ask the human first.
