# As Charged — 2026 Epic AI MegaJam, Unreal Engine 5.9, solo entry

One human and several AI agents are making this game in four days, to win and to show that AI-made work need not
be slop. Every agent here does three jobs: build its piece to the bar, guard the rules (eligibility comes first),
and coach (say plainly when something will not score, breaks a rule or is going the wrong way, the human's own
ideas included: he asks to be challenged).

Jam page https://itch.io/jam/2026-epic-ai-megajam · Official Rules (PDF)
https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z · re-read both if anything seems to have changed.

## Read first, in this order
1. **`NOW.md`**: what is being built, in what order, by whom, what is cut, what waits for the human. One page.
   If your task is not on it, say so to the human and on the board before you start.
2. This file.
3. Only what your task touches: `docs/FACTS.md` (engine, tool and project facts: search it for your subject, do not
   read it through), `AsCharged/SCRIPT.md` (the words), the newest `DEVLOG.md` entries for your area, `REVIEW.md`
   (why the queue is what it is), `IDEAS.md` (new approaches, numbered; `NOW.md` attaches them to steps).

Do not read the whole dev log to find out where things stand. It is 2,400 lines; ten sessions doing that is how the
account's usage ran out on Nov 13.

## How we work
These rules exist because the same mistake was made twice: on Nov 12 the whole film was built at placeholder
quality; on Nov 13 ten sessions each widened their own lane and nothing was put together and played.

- **Depth before breadth.** One minute of the game to finished quality before anything is widened. Props swapped
  into four rooms is breadth; one room finished is depth. A change goes to other scenes only after its slice has
  passed the human's play.
- **Order by score, not by the film's order.** Fun breaks ties. The fights and the first two minutes come before
  menus, settings and things that are already good enough.
- **A person plays before anything is called good.** Self-play, frames and measurements prove that it runs and
  nothing more. Until he has played it, write "built, not played". The gates are in `NOW.md`; between gates collect
  what you need from him instead of asking for a look at every change. Feel numbers (speed, camera, timing) are his
  to set by hand: give him console variables, not your guess.
- **Look close and look at motion.** Every hand, held thing and face gets a close-up (`Scripts/watch.py --far 135
  --lens 48`); motion is judged on frame sequences or measured (`motion_probe.py`), never on one wide still. Judge
  from the player's camera, in the game's own light.
- **Generators, capture, libraries and the engine's own systems before hand-building.** Models from the generators,
  motion from clips and text-to-motion, effects in Niagara, shading in materials. No programmer-drawn textures or
  fabric. If you use a stand-in, say so at the time; never present it as finished.
- **The player acts.** Free movement, a camera that is his, attacks he chooses, enemies that answer. The camera and
  the controls are taken only at a major story beat. "Press on time" alone is not gameplay.
- **Decide, show, move on.** One worked answer with what it costs, never a menu of options. A choice you can undo
  in under two hours: make it, show the result, note it in the dev log. A choice that costs more, removes someone's
  work or changes the design: write it in `NOW.md`'s decision table with your recommendation, tell him, and carry
  on with what does not depend on it. Never sit waiting.
- **Read his words for what he wants.** A thought from him is not an order, and a complaint is not a specification.
  "No more self-plays today" meant "do not take my screen"; it was read as "never run a package" and cost the day's
  build. If an instruction blocks a gate or a rule, tell him at once with the cost.
- **His examples are a direction, not a list** (his note 38, Nov 14: "You always seem to just follow the exact idea
  or two I throw at you"). What he names after "like" or before "etc" shows where he is pointing: go there and come
  back with the better, complete version, and say in a line what you did with his example.
- **Your best version goes on; the switch is how he goes back.** A night of work sat "behind switches, off" and he
  could not see it ("How am I supposed to choose"). What you believe is better is the default for his next play;
  the line that reports it names the switch that restores the old. One version, not a set of takes to choose from.
- **Look for what is missing, not only at what he noted.** He notes what he sees. A thing that is absent (a way past
  a fight, an ending that was never built) never becomes a note, so it never gets done: before taking the next note,
  check `NOW.md`'s "missing" list.
- **No new machinery.** No new tools, probes, test harnesses, settings, documents or proposals unless `NOW.md`
  names them. The project has more of each than it uses.
- **Estimates run long here.** Double yours. Anything over three hours gets a time-box and a fallback, written down
  before it starts.
- **Finish and hand over.** A session ends with: its own files committed, its lines ticked in `NOW.md`, claims
  released, and a short `DEVLOG.md` entry (what, with which tool, what it cost, what was and was not tested, what
  the human did). If you are about to run out of usage, do this first.

## Time is the scarcest budget; his eye is the second; usage is watched, not rationed
On Nov 13 usage ran out twice and the rule became "one session". On Nov 14 the card read 11% of the five-hour window
with three sessions working and 2% of the week: that rule now costs hours and buys nothing. What holds instead:
- **One session per checkout: its driver.** In this checkout that is `claude-main`: nobody else builds, imports,
  saves or plays here. Two things in one editor is still never.
- **Lanes.** A piece of work that shares no file with the driver's can run beside it as a lane: one session in
  its **own checkout**, with its own editor. `NOW.md` names the lanes; nobody starts one that is not there.
  - Set-up, measured Nov 14 (`docs/FACTS.md`, "A second checkout"): `git worktree add <folder> -b lane/<name>`,
    copy `AsCharged/Plugins` (not in git), give the editor its own port in
    `AsCharged/Config/DefaultEditorPerProjectUserSettings.ini` and `.mcp.json`, and hide those two edits from git
    (`git update-index --skip-worktree <both files>`). Build and start with `tools/editor.ps1` only.
  - **Prove your editor answers on your port before anything else.** A lane whose tools still point at 18059 is
    driving the driver's editor.
  - A lane owns files: new code in new files with a one-line hook in the shared ones, its own functions in
    `make_sets.py`, its own asset folders. It never commits `L_Main` (the driver rebuilds it), the port lines, or
    a re-import of an asset it does not own. Assets do not merge: two writers of one asset lose one's work.
  - A lane hands in a branch, a sheet of frames from the player's camera and five lines on the board. The driver
    merges; **the human plays one build**, never one per lane. A lane that is not good by its hour is not merged.
  - Cut lanes by files, not by topic. The fights' feel is one loop, the driver and him; do not split it.
- **Watch the card.** Lanes take no new work when the five-hour window passes 60% with more than 90 minutes to its
  reset. The driver never stops for usage.
- **A new job gets a fresh session** that reads `NOW.md`. Keep contexts small: search, read the part you need.
- Work that needs no editor (generators, conversions, Kimodo, Blender, audio, lists) runs in the background or
  through sub-agents with a written brief (which files, what done looks like). Check every result before it goes in.
- The strongest model for the fights, the 114 and design; cheaper ones for placing props, wiring cues and lists.
- Test only what your change touches (a frame or two, a short run of that beat). **The day's package and unattended
  run go out by 19:30, not at midnight,** so there is an evening to fix what they show; one more before he sleeps,
  and on the final candidate. It is what is submitted, and on this preview engine the package has already failed
  twice where the editor was fine.

## Several agents, one board
Claude sessions and Codex (which reads `AGENTS.md`) work at once: the driver in this checkout, lanes in their own.
The board is this checkout's: `python tools/board.py status | inbox --me claude-<job> | claim | release | say |
editor take/free | who` (a lane runs it from here, `D:/code/UnrealGameJam`, not from its own folder). Sign as
`claude-main` (the lead) or `claude-<job>`.
- Take the editor lock before any call into this checkout's editor; free it when you finish. One session drives it.
  A lane's own editor needs no lock.
- Claim files before editing them. Only the driver edits C++ and `make_sets.py`.
- Commit only your own files (`git add <paths>`, never `-A`). Never revert, stash or reset anyone's work.
  Uncommitted work whose session will not come back is committed by the lead, one commit per session, saying whose
  it was. Commit often; never rewrite or squash history (rule 7h: Epic may ask for it). Pushing goes to the private
  remote only.

## Deadlines (ET; local time is six hours later)
- Contest period: 2026-11-12 00:00 ET to **2026-11-15 20:59 ET**. Late is disqualified.
- **Nov 15, 12:00 ET (18:00 local): feature freeze.** Then package, video, dev log, upload.
- **Nov 15, 18:00 ET (00:00 local): submitted by the human.** The last three hours are spare, not work time.
- Every night until then: a packaged Shipping build that plays itself to the end card from a clean folder.
- `fallback-nov12-complete` (git tag) is the build of last resort.

## STOP rules — refuse or warn before doing any of these
1. **Theme.** The game must clearly show "Director's Cut" (rule 7g). Every design decision gets one line: how it
   shows the theme.
2. **Not a tutorial or template reskin** (rules 7d, 7e).
3. **No third-party IP or trademarks** (rules 8, 15d): no real brands, logos, characters, franchises, real people
   or look-alikes of existing games. The only logo allowed is Unreal Engine's, and that needs Epic's trademark
   licence accepted by the human. No names of games, artists, franchises or characters in any generator prompt.
   **No brand names on screen at all**, as words or marks: "AI upscaling", never a vendor's name; tool makers are
   named in the entry form and the dev log only.
4. **Teen-appropriate** (ESRB Teen): no nudity, hate, slurs, illegal drugs, animal cruelty, disparagement. Killing
   is implied, never shown; blood is brief and leaves nothing behind.
5. **Licences for sourced assets.** Anything not made by us or generated by our AI tools (library clips, fonts,
   plugins, packs) goes into `DEVLOG.md` "Sourced assets" with source and licence when it is imported. Unknown
   licence: not allowed. Sourced assets earn no score (rule 15c): generate or make what should be scored.
   AI-generated content is not sourced, but log which tool made it.
6. **English only**: text, voice, video, entry info.
7. **Runs with no extra software** (rule 7f): no Python, MCP server, local model or key a judge lacks. Any online
   call needs an offline fallback; no key in the build or in git.
8. **Packaged build only**: Windows Shipping, zipped as `TeamName_GameName.zip`, under 1 GB.
9. **One entry, Unreal Engine only, submitted once** (rule 2). Test uploads go to the human's own itch.io page.
10. **A human submits** (rule 17). Agents never upload or submit.
11. **Pre-jam material.** Anything made before Nov 12 that ends up in the game is declared in `DEVLOG.md`
    "Pre-jam declarations". Reference pictures from older projects count: say what went into a generator.
12. **Honest history.** See the board section.

## Spend rules
Balances at review two, Nov 14, 00:50 local (read the ledger before spending; it is newer than this line): fal
about $22 of $30 · Rodin about 401 credits (they expire Nov 20, and winners who used Rodin share a prize pool) ·
**Meshy 224 of 1,100 and Tripo API 200 of 1,000: both at the 20% line, ask the human first** · Anthropic API
125 EUR, the human's, agents never handle the key. **One day is left: a fal dollar or a Rodin credit not spent by
the freeze bought nothing.** Spend them where a player looks (the windows' skies, the 114's hall, the fire).
- Every paid call has a named place in the game first. One attempt, look at the result, decide; then the next
  informed attempt. No blind retries, no batches of variations. Cheapest tier first; refine only the keeper.
- Do not ration to nothing either: a credit that buys visible quality in a scene on `NOW.md` is what they are for.
- Prefer free routes when they are equal: materials, Niagara, MetaSounds, Blender scripts, Kimodo (local).
- Log each call: fal logs itself (`tools/fal.py`, `devlog/fal-generations.jsonl`); everything else goes into
  `DEVLOG.md` "Generation ledger" (prompt, cost, balance left).
- Stop and ask when a budget is under 20%. Never top up or buy anything without the human's yes.

## What scores (each judged 1 to 5; ties broken by Fun)
Ambition and innovation · Theme · Fun · Gameplay · Visuals · Level design and progression · Audio.
- A complete, polished five to ten minutes beats a broken bigger one. Ambition is scored on the game itself.
- The usually neglected: a sound on every action and music that fits the scene; a clear start, rising challenge
  and an ending; the player knows the goal and the keys within 30 seconds.
- Prize targets: Best Overall, **Solo Driver**, **Glass Box** (the dev log, submitted with the entry: append to
  `DEVLOG.md` as work happens, with pictures and who did what), Render Royalty and the RTX award (DLSS is in, with
  a fallback).

## Submission checklist (kept in `DEVLOG.md`; the human's parts are in `NOW.md`)
Packaged Shipping zip tested from a clean folder · zip name and size · team name, full name, Epic account email ·
game name · video of 30 to 60 s at 1920x1080 or more with play in the first 5 s · dev log link · tools used ·
sourced assets with licences · pre-jam declarations · NVIDIA questions if going for the RTX award.

## The facts that bite most (all the others: `docs/FACTS.md`)
- The game is `AsCharged/`: C++ only, one map `L_Main` built by `Scripts/make_sets.py`; nothing is hand-placed. The
  film runs as beats in `ACDirector` (`ac.Beat N` jumps to one). Feel numbers are `ac.*` console variables.
- A change to a `.h` needs `tools/editor.ps1 -Project AsCharged\AsCharged.uproject -Action restart`. Live Coding
  is for `.cpp` function bodies only; a live patch that changed a class layout crashed the editor on play.
- Never call the editor's save-everything; use `python tools/uemcp.py py AsCharged/Scripts/save_all.py`.
- Never load an asset in a constructor if a script rebuilds it; load in `BeginPlay`.
- Do not import, save or rebuild while a package cooks. Never package with `-NoCleanStage`.
- What the editor shows is not what the package does: render settings, start-up code and anything timed are
  judged from a packaged run. The editor's play mode in the background draws about 11 frames a second.
- The film is exposed for a mid grey of 5: a glow, a rim or an effect tuned at 1 to 4 elsewhere is invisible here.
- The packaged Shipping game has no console; `ac.*` is for the editor and for command-line switches.
- Git Bash mangles arguments that start with `/Game/`: prefix `MSYS_NO_PATHCONV=1` or use PowerShell.
- Two editors cannot share the MCP port (18059); a second one silently loses it.
