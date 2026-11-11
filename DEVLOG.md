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
| 2026-11-11 | Meshy MCP server added to `.mcp.json` (API key read from the `MESHY_API_KEY` env var, not stored). No assets generated pre-jam | Tool setup |

## Tools used
Fill in as they're actually used in the game (needed for the "Tools you used" field and partner prizes).

| Tool | What for |
|---|---|
| Unreal Engine 5.9 | Engine |
| Claude Code (Claude Opus) + Unreal MCP | Coding agent driving the editor |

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
