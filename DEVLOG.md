# Dev Log — 2026 Epic AI MegaJam (Unreal Engine, solo)

Running log for the Glass Box category and for verifying when things were made.
Add entries as work happens, newest at the bottom of each day.

## Pre-jam declarations
Everything below was prepared before the contest period (2026-11-12 00:00 ET),
as permitted by Official Rules 7(h): tools, agent configuration, MCP settings, scripts.
No gameplay, levels or art assets were created before the jam.

| Date | Item | Type |
|---|---|---|
| 2026-11-10 | Git repo with Unreal `.gitignore` and Git LFS `.gitattributes` | Version control config |
| 2026-11-11 | `CLAUDE.md`: jam rules and checklist for AI coding agents | Agent configuration |
| 2026-11-11 | This `DEVLOG.md` template | Documentation |
| 2026-11-11 | Unreal Engine 5.9 + Visual Studio toolchain setup; throwaway `TestProject` (not used in the game) | Tool setup |
| 2026-11-11 | Meshy installed as a global CLI (`meshy-cli`), logged in with the user's own account; the Meshy MCP server was tried first and dropped in favour of the CLI. No assets generated pre-jam | Tool setup |
| 2026-11-11 | fal API key stored in the user environment variable `FAL_KEY` (not in the repo). Key check sent an empty request that queued one default-prompt flux image; output never retrieved, saved or used. No fal assets exist | Tool setup |
| 2026-11-11 | `tools/fal.py`: shell client for fal generation (search, price, run, fetch) with a $ cap, a pre-jam guard and a per-job log in `devlog/fal-generations.jsonl`. Tool only; no assets generated | Script |
| 2026-11-11 | Hyper3D (Rodin) installed as a global CLI (`@hyper3d/cli`), logged in with the user's own account; chosen over its MCP server for scriptability. No assets generated pre-jam | Tool setup |
| 2026-11-11 | Unreal editor MCP server set to start with the editor (`bAutoStartServer=True` in the throwaway project's `Config/DefaultEditorPerProjectUserSettings.ini`) | MCP settings |
| 2026-11-11 | `tools/uemcp.py`: shell client for the editor's MCP server (list toolsets, call tools, run editor Python, save captured frames) | Script |
| 2026-11-11 | `tools/package.ps1`: command-line Windows package (BuildCookRun), zip with one top folder, 1 GB size check | Script |
| 2026-11-11 | `tools/smoke.ps1`: extracts a packaged zip to a clean folder, starts the game, captures frames, checks for a clean exit | Script |
| 2026-11-11 | `tools/blender/pipeline_probe.py`: Blender to Unreal export test on a throwaway shape (a bent column; a tool test, never game content) | Script |
| 2026-11-11 | `devlog/img/2026-11-11-*.png`: four pictures of the tool tests below (Epic's template level and the throwaway shape) | Documentation |

## Tools used
Fill in as they're actually used in the game (needed for the "Tools you used" field and partner prizes).

| Tool | What for |
|---|---|
| Unreal Engine 5.9 | Engine |
| Claude Code (Claude Fable 5.2 leading; Opus and Sonnet 5.5 for setup) + Unreal MCP | Coding agent driving the editor |

## Sourced assets (non-original, with license)
Add every non-original asset the moment it's imported. AI-generated content isn't a sourced asset.

| Asset | Source | License | Where used |
|---|---|---|---|

## Submission checklist
- [ ] Packaged Windows Shipping build, tested from the extracted zip
- [ ] `TeamName_GameName.zip`, under 1 GB, uploaded to my itch.io page and submitted to the jam
- [ ] Team name, full name, Epic-account email, team owner
- [ ] Game name
- [ ] Gameplay video 30–60 s at 1920x1080+, gameplay in the first 5 s
- [ ] Dev log link
- [ ] Tools used
- [ ] Sourced assets list
- [ ] Pre-jam declarations

## Log

### 2026-11-11 (pre-jam)
- Set up UE 5.9. First test project failed to compile: UE 5.9 bans the MSVC 14.51 toolchain
  that VS 2026 ships by default. Fix: installed the MSVC 14.50 component through the VS Installer;
  TestProject editor target then compiled successfully.

#### Three proofs before the start (tools only, on the throwaway TestProject)
Who did what: the human opened the editor and answered three questions. Claude (Fable 5.2, in
Claude Code) did the rest and wrote this entry. Nothing here is game content.

**1. The agent can see and drive the editor.**
- Problem: the editor's MCP server refused connections even with the Unreal MCP plugin on.
  Cause, read from the plugin's source: `bAutoStartServer` defaults to false. Fix: one line in the
  project's `Config/DefaultEditorPerProjectUserSettings.ini`; the server then listens on
  `127.0.0.1:8000/mcp` as soon as the editor opens.
- The server exposes 112 toolsets behind four meta-tools: Blueprints, materials, Niagara,
  MetaSounds, UMG, Sequencer, Control Rig, AI, mesh/texture/audio import, play-in-editor, input
  injection, console, logs, live coding, profiling, scene capture, and Python in the editor.
- Seeing: stills of the level (offscreen) and of the player's camera during play work even with
  the editor minimised. Video recording needs the editor window visible.
- Driving: Claude started play mode, held the move stick, jumped, and captured the frame mid-air:
  ![The agent drives the template character](devlog/img/2026-11-11-agent-drives-testproject.png)

**2. A Windows Shipping package builds and runs from the command line.**
- `tools/package.ps1` on TestProject: 5.6 minutes, 543 MB on disk, 389 MB zipped. That is the
  floor for a template-sized game, so the 1 GB limit leaves about 600 MB for our own content.
- `tools/smoke.ps1` extracted the zip to a clean temp folder, started the game windowed, moved the
  view to two cameras, saved a screenshot of each and let the game exit: no crash, 53 seconds.
  ![Frame written by the packaged build itself](devlog/img/2026-11-11-packaged-build-frame.png)
- The package carries app-local runtime DLLs so it starts without a Visual C++ install.

**3. Blender to Unreal keeps a skeleton intact.**
- Test object: a 2 m column on a four-bone chain with a side arm and a nose marker, plus a
  one-second bend, built and exported by script in background Blender 5.1.
- Checked in Unreal against numbers recorded in Blender: bone names and parents, bounds, and every
  bone's position at rest and at the animation's peak.
- GLB: exact. 0.000 cm position error, bones at scale 1, no extra root bone. One catch found and
  fixed: without "slide to zero" the clip starts one frame late (0.55 cm error at the peak).
- FBX: positions exact, but every bone arrives with scale 100 (the unit conversion lands on the
  root bone). Decision: skeletal assets travel as GLB.
- Axes: Blender (x, y, z) metres become Unreal (100x, -100y, 100z) centimetres, so a character
  facing -Y in Blender faces +Y in Unreal.
  ![The probe in Blender](devlog/img/2026-11-11-probe-in-blender.png)
  ![Both imports posed in Unreal](devlog/img/2026-11-11-probe-in-unreal.png)
