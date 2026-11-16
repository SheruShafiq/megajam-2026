# As Charged: 2026 Epic AI MegaJam, Unreal Engine 5.9, solo entry

**Submitted 2026-11-16 02:30:32 local, 28 minutes before the close (02:59 local = Nov 15 20:59 ET). The jam is over: no more
builds, packages or uploads for it.** Entry: itch.io/jam/2026-epic-ai-megajam/rate/5365220. Game page: https://sheru7000.itch.io/as-charged.
Video: https://youtu.be/HH55Lqa3fJw. Dev log page: https://claude.ai/artifact/4oWhHb6FpXrkJox3SNXmuC. Winners by 2027-01-29.
**Until then, never without his word:** replace, rename, hide or delete the zip on itch, the itch page (Public), the video (unlisted
or public) or the dev log page (shared by link), or edit any of them. The submitted build is commit 2596d586,
`Packaged/AsCharged/NumaNuma_AsCharged.zip`: keep that file. What was submitted and checked: `devlog/SUBMISSION_CHECKLIST.md`.
Official Rules 17: the submission is made by the entrant, not by an AI agent. He saved it himself at 02:43; no agent edits or
re-saves the jam submission again. Publicity done and Reddit drafts: `devlog/PUBLICITY.md`.
The rules below are kept as the record of what the entry had to meet. Rules PDF: https://epicgames.box.com/s/a7xcgl07fqoieeb99sjtd3juhj4agc4z

## Rules that disqualify: refuse or warn first
- Theme "Director's Cut" must show clearly. Not a tutorial or template reskin.
- No third-party IP: no brands, logos, real people, franchises or look-alikes; no brand or tool names on screen;
  none in generator prompts. Only the Unreal Engine logo, and only with his trademark licence.
- Teen-appropriate (ESRB Teen). English only.
- Runs with no extra software: no Python, MCP, local model or key in the build or git; online calls need an offline fallback.
- Windows Shipping package, zipped as `NumaNuma_AsCharged.zip` (team NumaNuma, his word), under 1 GB. One entry, solo.
- He submits. Claude may fill the itch page and jam form through his Chrome only on his go: save a draft, confirm before Submit.
- Sourced assets (not made by us or our AI tools) go into `DEVLOG.md` "Sourced assets" with their licence; an unknown
  licence is not allowed. Pre-jam material is declared there too.
- Honest history: never rewrite or squash git; push only to `origin` (private).
- Paid calls need a named place in the game: one attempt, then look. fal logs itself (`tools/fal.py`); log others in
  `DEVLOG.md` "Generation ledger". Never top up or buy.

## How he works
- He made the characters: rig and dress them, never regenerate. New motion only from generated video + GEM-X.
- Feel numbers (speed, camera, timing) are his: give him `ac.*` console variables, not your guess.
- Short answers (~10 lines), one recommendation, a plain warning when something won't score or breaks a rule.
- `DEVLOG.md` and `devlog/` are submission material (Glass Box): append what changed, the tool, the cost, and what was and wasn't tested.

## Build, package, run (PowerShell, from the repo root)
- The game is `AsCharged/`: C++ only. One map, `L_Main`, is built by `python tools/uemcp.py py AsCharged/Scripts/make_sets.py`
  (nothing hand-placed). The film runs as beats in `ACDirector` (`ac.Beat N`); feel variables are in `ACTuning.cpp`.
- Editor: `tools/editor.ps1 -Project AsCharged\AsCharged.uproject -Action start|stop|restart|build` (MCP port 18059;
  from a shell, use `python tools/uemcp.py py <file.py>`). After a `.h` change, use `restart`; Live Coding is for `.cpp` bodies only.
- Save: `python tools/uemcp.py py AsCharged/Scripts/save_all.py`, never the editor's save-everything (it froze the editor).
- Package (editor stopped first): `tools/package.ps1 -Project AsCharged\AsCharged.uproject -ZipName NumaNuma_AsCharged`
  writes `Packaged\AsCharged\NumaNuma_AsCharged.zip`.
- Unattended run: `AsCharged\Scripts\selfplay.ps1 -Zip Packaged\AsCharged\NumaNuma_AsCharged.zip -Extra "-nosound -RenderOffScreen"`.
- For his play: unzip to `D:\Play\AsCharged_HHMM` and run `AsCharged.exe -windowed -ResX=2560 -ResY=1440`.

## Facts that crash things
- Never load an asset in a constructor if a script rebuilds it; load it in `BeginPlay`.
- Never import, save or rebuild while a package cooks. Never package with `-NoCleanStage`.
- A `-game` run counts as the editor for `editor.ps1` and takes port 18059 if the editor is down. Check for a running game first.
- Packaged runs share `%LOCALAPPDATA%\AsCharged\Saved`: never self-play while he plays.
- Never use the engine's movie player for a loading screen (the package crashed at launch).
- The editor is not the package: judge render settings, start-up and timing in a packaged run. Shipping has no console.
- The film is exposed for a mid grey of 5: a glow or effect at 1-4 is invisible.
- Git Bash mangles args starting `/Game/`: prefix `MSYS_NO_PATHCONV=1` or use PowerShell.
- Crash offsets from a package: `python tools/symbolize.py AsCharged/Binaries/Win64/AsCharged-Win64-Shipping.exe <offsets>`.

Old plans, notes, facts and the script are in `archive/`, which is not read by default. Grep it only when stuck.
