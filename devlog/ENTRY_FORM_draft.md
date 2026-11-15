# Entry form text, drafted (claude-side, Nov 14 night)

Paste-ready text for the jam's submission fields, condensed from `DEVLOG.md` ("Tools used", "Sourced assets",
"Pre-jam declarations"). **The dev log is the source: re-check against it on Nov 15 before pasting**, since the game
changes until the freeze. Fields only the human can fill (team name, full name, Epic account email) are left out.
Brand and tool names are allowed here and in the dev log only, never on screen (Official Rules 8, 15d).

## Game name
As Charged

## One line
A court shows three cuts of one night and calls it murder; you play the night uncut, the Director's Cut.

## How it shows the theme (Director's Cut)
The court's case is built from edited recordings: three short exhibits, each cut to make the accused look like a
murderer. The court's reel ends, a clapperboard opens the same night as the Director's Cut, and that is the game:
you play the whole night, uncut, every fall a new take, and see what each exhibit left out, before the court asks
for his plea again.

## Tools used
- **Unreal Engine 5.9** (C++; Niagara for effects; Chaos Cloth for coats and curtains)
- **Claude Code** (Anthropic): the coding agent; wrote the C++, drove the editor through the Unreal MCP server,
  built the level by script, rigged and fitted the characters in Blender, ran the generators
- **Codex** (OpenAI): second coding agent; prop generations and an integration pass
- **Meshy**: the cast, modelled by the human; its auto-rig as reference joints; library and text-to-motion clips
- **Hyper3D Rodin**: the first cast, held props, furniture and street pieces
- **Tripo**: environment models for the court, the kitchen and the bedroom
- **Blender 5.1** (scripted): fitting, weights, the house and the roof's stairhead, small props
- **NVIDIA Kimodo** (local): text-to-motion for the judge's gavel
- **NVIDIA GEM-X** (local): motion solved from video
- **fal**: ElevenLabs sound effects v3 and speech v4 (every sound and voice), Google Lyria 3.5 (the music), Kling 4.0
  Flash (performer videos for motion), Seedream v5 (their first frames), Z-Image Turbo and Patina (the house's
  surfaces and pictures)
- **NVIDIA DLSS 4.5** Super Resolution (on RTX cards; the engine's upscaler elsewhere)
- **Python** (Pillow, numpy, faster-whisper for checking spoken words)
*Check against the dev log's Tools table on the day; drop anything that did not end up in the shipped game.*

## Sourced assets, with licences
| Asset | Source | Licence |
|---|---|---|
| Sword attack clips (11) on Vee, the faceless and the accused | Meshy animation library, applied to our own models | Meshy Terms of Service 2.3 and 3.1 (royalty-free with a paid plan's output) |
| Mixamo animations: Vee's guard and knife blows, candidates behind switches | mixamo.com (Adobe), the human's account | Adobe General Terms / Mixamo FAQ: free in games, files not redistributed alone |
| Mannequin animations (walk, jog, hit reactions, deaths), retargeted | Unreal Engine 5.9 template content | Unreal Engine EULA |
| Cinzel, Courier Prime, Lato (fonts) | Google Fonts / the families' repositories | SIL Open Font License 1.1 (licences ship with the game) |
| Roboto (font) | Ships with Unreal Engine | Apache License 2.0 |
| NVIDIA DLSS plugin 8.7.2 | developer.nvidia.com | NVIDIA RTX SDK License |
*Everything else is ours or made with the AI tools above. If the human's wife's performance stays in the game,
it needs his answer on the rules and her consent (dev log, "A performer who is not on the team").*

## Pre-jam declarations (Official Rules 7h)
Prepared before 2026-11-12 00:00 ET, no game content: version control setup; agent configuration (`CLAUDE.md`); the
tools installed and logged in (Meshy, Rodin and Tripo command-line tools, the fal key, the Unreal MCP server);
command-line scripts for generation, packaging, smoke tests, posing and audio checks; a port of NVIDIA's DLSS
plugin to UE 5.9 (our edits only); research notes and a four-day plan written after the theme reveal. No gameplay,
level, art, sound or text that is in the game was made before the jam. Full list with dates: `DEVLOG.md`,
"Pre-jam declarations".

## NVIDIA questions (RTX award)
*The form asks: check the NVIDIA features used and describe how. Tick only what the final package proves (N1, N2 on
`NOW.md`); drop a paragraph whose feature did not ship. Rule 15(d) keeps every vendor name off the screen, so the
game calls these "AI upscaling" and "frame generation"; this form and the dev log are where they are named.*

**Boxes:** NVIDIA DLSS 4.5 · RTX Mega Geometry (only if N2 ships)

**NVIDIA DLSS 4.5 (Super Resolution; Frame Generation and Reflex if N1 ships).** NVIDIA's DLSS 4.5 Unreal plugin
(8.7.2) is in the packaged game. NVIDIA ships it for UE 5.8; we ported it to the jam's UE 5.9 preview ourselves (format
casts and version stamps; `tools/dlss59-port.ps1`, dev log Nov 11). On an RTX card the game renders at 67% and DLSS
Super Resolution rebuilds the full picture (its 4.5 model); elsewhere the engine's TSR takes over, so the game runs on
any card. The settings call it "AI upscaling" (the jam's rules bar trademarks on screen) and say whether it is running
on this machine. [If N1: DLSS Frame Generation and Reflex are on by default on RTX 40 and 50 cards, with a switch.]
**How to check:** the build ships `nvngx_dlss.dll`; start with `-ACDLSS=1` or `-ACDLSS=0` to force it either way; the
game's frame report (`Saved/PlayNotes`) and log name the upscaler in use (`Creating NGX DLSS Feature ...`); DLSS's own
on-screen indicator works through NVIDIA's registry switch. Frames and frame times on vs off: dev log, [section].

**RTX Mega Geometry (only if N2 ships).** Our generated props are dense (Tripo and Rodin meshes) and run on Nanite.
Ray tracing uses the engine's cluster acceleration structures (`r.RayTracing.Nanite.Mode 2`), built through NVIDIA's
cluster operations on RTX cards (NVAPI), so Lumen's hardware rays and shadows see the full-detail meshes, not reduced
stand-ins. This is the stock UE 5.9 path, not the NvRTX branch (which stops at UE 5.8); we say so plainly and leave the
call to the judges. **How to check:** dev log, [section]: frames with it on and off, frame times, the setting.

**Also from NVIDIA, during development (not award features):** Kimodo (text to motion, the judge's gavel strike) and
GEM-X (motion solved from video), both run locally on an RTX 4090; the 4090 for Lumen hardware ray tracing throughout.
