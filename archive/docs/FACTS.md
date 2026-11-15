# Engine, tool and project facts (reference)

Moved here from `CLAUDE.md` on 2026-11-13 by the review session, word for word, so the rulebook stays short.
Nothing here is a priority or a rule about what to build: that is `NOW.md`. Search this file when you touch the
thing a fact is about (packaging, Live Coding, Niagara, poses, audio, camera, the launch). Add new facts here,
under the right heading, one or two lines each, with the date. Status notes do not belong here.

Some entries describe how the game was on Nov 12-13 and may be overtaken by `NOW.md` (the sword in the last
charge, the camera numbers, the fights). Where they disagree, `NOW.md` and the code win.

## Environment notes
- UE 5.9 at `C:\Program Files\Epic Games\UE_5.9`. VS Community 2026 at
  `C:\Program Files\Microsoft Visual Studio\18\Community`. UE 5.9 rejects MSVC 14.51;
  it needs the **MSVC 14.50** toolset (component `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`).
- Unreal MCP: enable "All Toolsets" plugin. The jam project serves at `http://127.0.0.1:18059/mcp`
- A `-game` run (a recording or a benchmark) started while the editor is down takes the editor's MCP port (18059); the editor then comes up without its tools ("toolset not found"). Start such runs only with the editor already up, or close them before restarting it. (Nov 14 night, claude-notes and claude-vidmo.)
  (set by `tools/new_project.ps1`, matched by `.mcp.json`). The engine default, 8000, is avoided:
  another program held it once and the editor's server silently failed to start. The throwaway
  TestProject still uses 8000 (`UE_MCP_URL=http://127.0.0.1:8000/mcp python tools/uemcp.py ...`).
- Git + LFS is set up; binary/asset types are tracked via `.gitattributes`.

## Tool facts proven on 2026-11-11 (details in DEVLOG.md)
- **The editor's MCP server is off by default**, even with the plugin on. Put this in the project's
  `Config/DefaultEditorPerProjectUserSettings.ini` so it starts with the editor:
  `[/Script/ModelContextProtocol.ModelContextProtocolSettings]` then `bAutoStartServer=True`.
- If the session's `unreal` connector is down, `python tools/uemcp.py` reaches the same server from a
  shell: `toolset <Toolset>`, `schema <Toolset.Tool>`, `tool <Toolset.Tool> '<json>'`, `py <file.py>`.
  The server shows four meta-tools; 112 toolsets sit behind `list_toolsets` / `call_tool`.
  Editor Python is `editor_toolset.toolsets.python_scripting.PythonScriptingTools.execute_python`
  (call its `read_me` once first; look APIs up with `get_symbol` as `Class.member`).
- **Seeing.** `SceneCaptureToolset.CaptureGameViewport` during play is the frame to judge looks on;
  it works with the editor minimised. Offscreen `Capture` has no Lumen history (black shadows), so
  use it for layout only. Video recording needs the editor window visible on a screen.
- **Driving.** `EditorAppToolset.StartPIE` / `StopPIE`, `InputToolset.ApplyInput` with Enhanced Input
  action paths. Skeletal mesh bounds do not follow the pose; read bones with `AnimPoseExtensions`.
- **Packaging.** `tools/package.ps1 -Project <uproject> -ZipName TeamName_GameName`, then
  `tools/smoke.ps1 -Zip <zip> -Views <views.json>` (needs the AgentLook plugin enabled) runs the
  build from a clean folder and saves its screenshots. Baseline: the bare template is 389 MB zipped
  and packages in under 6 minutes.
- **Blender to Unreal.** Skeletal assets travel as GLB with `export_anim_slide_to_zero=True`: exact
  positions, bone scale 1. Blender FBX arrives with bone scale 100; do not use it for skeletons.
  Blender (x, y, z) metres become Unreal (100x, -100y, 100z) centimetres.
- **C++ loop.** `LiveCodingToolset.CompileLiveCoding` through the MCP: a changed function is live in
  about 9 s, a new class or property in about 16 s, no editor restart. Live Coding leaves the DLL on
  disk stale, so run `tools/editor.ps1 -Action restart` (exit, build, relaunch; under a minute)
  before packaging or after a crash. `tools/editor.ps1 -Action start` waits until tools answer.
- **New project.** `tools/new_project.ps1 -Name <Name>` writes an empty C++ project (no template
  content) with MCP and toolsets on; it refuses to run before the contest period. Keep the project
  path short: UnrealBuildTool fails past 260 characters.
- **Poses.** `tools/pose/posekit.py` solves a pose from a few targets written as [forward, left, up]
  in cm (hips, chest, head, hands, feet); `tools/pose/pose_shot.py` writes it as an AnimSequence and
  photographs it side-on. Dump a skeleton first with `tools/pose/ue_dump_skeleton.py`. The default
  bone names are the Unreal mannequin's; pass a `BoneMap` for another rig.
- **Motion.** `tools/strip.py` slows play, drives inputs and tiles stills about 20 ms of game time
  apart into one sheet (`tools/sheet.py`). PIL, numpy, ImageMagick and ffmpeg are installed.
- **Git Bash mangles arguments that start with `/Game/`**: prefix the command with
  `MSYS_NO_PATHCONV=1`, or call from PowerShell.
- **Engine.** UE 5.9 here is the "MegaJam Preview" (unstable by Epic's own description). Known 5.9
  issues that touch us: scripted Blueprint root swaps and Deformer Graph undo can crash the editor;
  never package with `-NoCleanStage`.
- **DLSS (RTX Award).** NVIDIA's DLSS 4.5 plugin officially stops at UE 5.8, but a parallel session
  ported 8.7.2 to 5.9 on 2026-11-11 (format casts, descriptors restamped; see DEVLOG) and DLSS Super
  Resolution ran in the 5.9 editor on the 4090. Still unproven: a packaged Shipping build with DLSS.
  The ported plugin goes into the jam project's `Plugins` folder after the start, with a TSR fallback
  for non-RTX machines (rule 7f).
- **Two editors cannot share an MCP port.** A second editor (another session's probe) silently loses
  the bind. Only one session drives the jam project's editor; probes use their own port.
- **A second checkout (a lane) works beside the driver; a second editor on the same folder does not.** Measured
  Nov 14, 14:26-14:40, by the review session, with the driver's editor up and Live Coding on:
  - `git worktree add <folder> -b lane/<name>`: 14 s, 4.8 GB (the 12 GB history is shared). `AsCharged/Plugins`
    (DLSS, 877 MB) is not in git: copy it in or the project will not load.
  - The port is `ServerPortNumber` in `AsCharged/Config/DefaultEditorPerProjectUserSettings.ini`; `.mcp.json` and
    `tools/uemcp.py` read the same number. A game started from the second checkout with 18061 there answered on
    18061 and left 18059 alone. Both files are tracked: `git update-index --skip-worktree` them in the lane so
    the lane's port never reaches `main`. A session's own `mcp__unreal__*` tools are bound when the session
    starts: start it inside the lane's folder after the port is set, or use `tools/uemcp.py` only.
  - **Building while any editor has Live Coding on is refused** ("Unable to build while Live Coding is active":
    the guard is keyed on the engine's `UnrealEditor.exe`, so it is engine-wide, not per project). `Build.bat ...
    -NoHotReloadFromIDE` lifts it; `tools/editor.ps1` already passes it. The game module built in 81 s
    (2.5 GB of `Intermediate`). The driver built its own module while the second checkout's game was running.
  - Same folder, never: one module file (a running game or editor holds it against a header rebuild), binary
    assets saved over each other, one `L_Main` rebuilt whole by `make_sets.py`.
  - The working tree here had 231 house assets and seven rigs re-imported and uncommitted on Nov 14: a worktree
    is the last **commit**, not what the driver's editor shows.

## The jam project: AsCharged (facts from day 1, 2026-11-12)
Read `PLAN.md` for the design and the status block at the top of today's entry in `DEVLOG.md` first.
- **Effects installed** (Nov 13, 13:45, claude-fx): new fire, sparks thrown off the blade, blood, all in the game and
  looked at (`devlog/img/fxcheck`). Still wanted: the human's eye on them at game speed.
- **What exists.** `AsCharged/` is the game: C++ only (no Blueprints), one map `L_Main` holding every
  set, built by script. The film runs as beats in `ACDirector` (`EACBeat`, numbered in the header);
  `ac.Beat N` jumps to one (0 practice room, 11 first duel, 13 blades and bullets, 17 roof, 21 last
  charge). Feel numbers are `ac.*` console variables (`ACTuning.cpp`).
- **Everything is rebuilt by script; nothing is hand-placed.** After changing a script, run it:
  - `python tools/uemcp.py py AsCharged/Scripts/make_sets.py` rebuilds the level (sets, lights, marks, shots, cast).
  - `python AsCharged/Scripts/bake_poses.py --set AsCharged/Poses/fighter.json --body <accused|wife|brother|faceless> --no-shots`
    bakes poses; `--header-only` rewrites `ACPoses.h` without the editor. New poses go at the END of `fighter.json`.
  - `python AsCharged/Scripts/stage.py --bake --pairs "Parry:E_Strike,..."` photographs pose pairs in the duel frame.
  - `python AsCharged/Scripts/lookbook.py` captures one frame per key shot (the look is judged on this sheet).
  - `python AsCharged/Scripts/gen_sounds.py [--only name]` then `python tools/uemcp.py py AsCharged/Scripts/import_audio.py`.
  - `python AsCharged/Scripts/import_assets.py` re-imports bodies and props (Rodin FBX goes through `Scripts/blender/prep_body.py` to GLB).
  - `tools/package.ps1 -Project AsCharged\AsCharged.uproject -ZipName Dev_AsCharged`, then
    `AsCharged/Scripts/selfplay.ps1 -Zip Packaged\AsCharged\Dev_AsCharged.zip`: the packaged game plays itself to
    the end card from a clean folder and saves a screenshot per beat. Do not rebuild the editor while a package cooks.
  - `python AsCharged/Scripts/make_fx.py` rebuilds the particle effects (Niagara) and their materials: it writes the
    noise picture with numpy, runs `make_fx_materials.py` in the editor, then builds each system through the MCP's
    `NiagaraToolsets.NiagaraToolset_System` (helpers in `fx_lib.py`). Then `save_all.py`.
- **Effects are particle systems, never moving meshes** (the human threw out cone "flames" on Nov 12: "no more
  shortcuts"). Facts paid for that day:
  - Never load an asset in a class constructor (`ConstructorHelpers`) if a script rebuilds that asset: the engine pins
    it and what it pulls in, and editing or deleting a pinned asset stops the editor ("!IsRooted()"). Load it in
    `BeginPlay`; `/Game/FX` is always cooked. `make_fx.py` empties a system in place and never deletes one.
  - Brightness is in the picture's own terms: the film is exposed for a mid grey of 5, a lit window glows at 22, flame
    is about 20. An effect at 2 to 4 is invisible. A lamp half a metre from a wall bleaches it; `AACFire` therefore has
    two lamps (figures only at the flames; the place from two metres off the wall, the actor facing away from the wall).
  - Sprites that add light stack to a white cloud. Flame and smoke use alpha composite: thin parts add, thick parts cover.
  - The engine's Fountain emitter turns every sprite a random 0 to 360 degrees; set the angle range for anything upright.
    Sprite UV y is 0 at the top; with the renderer's pivot at y 1 a sprite stands on its foot.
  - Judge a crowd of sprites, not one: identical tongues made a flat-topped wedge until height followed each particle's life.
  - Systems: `NS_Fire` (the fire actor), `NS_Sparks` (user values Count, Speed) and `NS_Shot` (Length), the last two
    spawned by `UACCombatSubsystem::Sparks` and `Tracer` along their forward (X). To look at one on its own:
    `ac.Fx sparks|heavy|shot` fires it a step in front of the player (go to `ac.Beat 0` first); photograph with
    `tools/strip.py --slomo 0.12 --slomo-command ac.TimeScale --console "ac.Fx heavy" --keep`.
  - Size effects for the camera's distance, not for the real thing: a spark as small as a spark is a grey pixel.
  - Tool quirks: wait out "compile is in flight" and "slow task" (`fx_lib.call` does); `ApplyStackIssueFix` applies the
    fix and then reports the issue missing; read the issue list again after every fix.
- **Compile rule.** A change to a `.h` (new class, member, UPROPERTY, enum used by reflection) needs
  `tools/editor.ps1 -Project AsCharged\AsCharged.uproject -Action restart` (about 40 s). Only `.cpp` function bodies may
  be patched with `LiveCodingToolset.CompileLiveCoding`. A live patch that changed class layout crashed the editor on play.
- **Saving.** Never call the editor's save-everything (`save_dirty_packages`): it froze the editor. Use
  `python tools/uemcp.py py AsCharged/Scripts/save_all.py` (folder by folder) before a restart or commit.
- **Console variables.** Setting one from code after it was typed in the console needs `ECVF_SetByConsole`;
  play start resets the tuning switches. The pose stage (`ac.StagePoseA/B`) holds the game still: leave it off.
- **Shell.** Bash heredocs with code in them have failed to parse here; write a script file with the Write tool and
  run it. With `MSYS_NO_PATHCONV=1`, give Windows-style paths (`C:/...`), not `/c/...`.
- **Rodin.** Rig template name is `human_UE`. 0.5 credit per generate, 0.5 per rig. The balance updates a minute late.
- **fal.** Sounds under about 1 s can come back silent; `gen_sounds.py` flags them. Lyria returns about 3 minutes per $0.10.
- **Cast.** Four bodies, one skeleton family: accused, wife, brother, faceless (judge, gallery, last charge).
- **Collision set by script does not stick.** A static mesh actor takes its collision back from the mesh asset
  when the level loads. Set collision responses in code at play start (see `LiftWallsBetween`), not in `make_sets.py`.
- **Lettering.** All HUD text goes through `AACHUD::Type` (engine font; faces Light, Regular, Italic, Bold; tracking
  in thousandths). The plain canvas text item ignores letter spacing, so `Type` shapes the line first.
- **Test the failure path.** Self-play parries everything. Also run a beat with no input (`strip.py --console "ac.Beat 11"`
  without `ac.AutoPlay 1`): that is how the camera-in-the-head fault and the stuck test switch were found.
- **A hand with nerves.** `python AsCharged/Scripts/hand.py --reaction 300 [--beat 11 --until 18]` plays the film in the
  editor with human reaction times (`ac.AutoHuman`) and prints blows met, blows taken and retakes per beat. Run it after
  any change to timing, attack strings or the retake code. Per-blow teaching ease is `FACAttack(...).Eased(steps)`.
- **Ears by measurement.** `python AsCharged/Scripts/listen.py [--beat N --until M]` records the engine's final mix during
  self-play and prints loudness and peak per beat. `python AsCharged/Scripts/gen_sounds.py --remaster` converts every sound
  again from the files already paid for (it never generates), then run `import_audio.py`. Targets: speech -19 LUFS, whole
  film about -21, last charge about -17, no peak above -1 dBFS. Levels live in `ACDirector::Score` and `ACSoundBank.cpp`.
- **How he fights (the human's choice, Nov 12 evening): pistol in the right hand, knife in the left.** Left mouse fires
  (six rounds, R reloads), right mouse raises the knife (on time: a bullet or a blade is knocked away, the frame holds,
  the next shot is steady and counts double; held: blades only, and it wears), Space is a step. No aim button. No
  katanas anywhere: the wife has a knife. `EACTool::Knife` is the scheme in every fight; `Sword` survives only in the
  last charge until that is remade; `ac.Tool knife|sword|pistol` switches for tests. He will not shoot anyone with
  `bImmuneToShots` (the shot is refused). Enemies answer in kind: `AACEnemy::IsOpen`, `TakeBlow`, `TakeShot`, `Spend`.
- **Things are held.** Per-body grips live in `AACFighter::SetBody` (from `Handoff/held/grips.json`: r_fist, l_fist);
  finger curls are one-frame clips `A_Grip_<Thing>_<R|L>` laid over the fingers last (`UACAnimInstance::SetGrip`);
  held models are generated and imported with `import_assets.py --only held` into `/Game/Props/Held`. A raised pistol
  is always the clip `A_Pistol_Aim` (the keyed Aim pose held the hand thumb-down). Action clips never move the root.
- **Nobody leaves a set.** The player steps 24 cm, does not walk off ledges, is shoved along the ground (never
  launched), and a fall below the sets ends the take. A parapet lower than the step height is a ramp off the roof.
- **Builds reach the human's laptop over the home network**: `python -m http.server 8765 --bind 192.168.2.72
  --directory Packaged/share` (he said yes to this on Nov 12; one folder, builds only), zip copied there as
  `AsCharged_HHMM.zip`. He plays through a video stream otherwise, and timing cannot be judged through one.
- **Test hands play at a fixed frame step** (`hand.py --fps 30|60`, `motion_probe.py`): the editor in the background
  draws about 11 frames a second and no timing can be read from that. The film's effect clocks use the application's
  frame time for the same reason.
- **Motion by measurement.** `python AsCharged/Scripts/motion_probe.py --beat N --seconds S [--human 300] [--name x]`
  plays at a fixed 60 steps a second and counts, per fighter: still frames (the pose of the frame before, a statue),
  pops, capsule jumps, spins, hit-freezes; chart and report in `devlog/motion`. Nov 12, first duel: the accused under
  a millimetre of movement on 86 % of frames (keyed stances are dead between keys), the clip-driven wife 10 %. The bar
  for every new move and stance: no statue frames. Run it after any animation change.
- **Marks from a play session.** M (or `ac.Mark`) keeps a screenshot and a line of state in `Saved/PlayNotes`
  (`%LOCALAPPDATA%\AsCharged\Saved\PlayNotes` for a package). Read them after the human plays; `selfplay.ps1 -Extra
  "-ACMarkTest"` proves the path in a package. The packaged Shipping game has no console: `ac.*` commands are for
  the editor's play mode and for switches read from the command line.
- **Settings.** Every player setting is one entry in the table in `ACSettings.cpp` (label, help, apply, why blocked); the
  screen (`AACHUD::DrawSettings`) is drawn from it. Reach it with ESC then S. Test it with the console (`ac.Menu open tab
  page2 row3 right`) or in a package with `selfplay.ps1 -Extra "-ACMenuShots"`. `ac.NoSettings 1` skips them at play start.
  Only add a setting that really does something; say so in its help where a wish cannot be met from inside a game.
- **Render settings need a packaged first launch.** Hit lighting looked fine in the editor and made a packaged first launch
  run at 8 frames a second for 40 seconds. The editor's play mode is itself capped near 11 fps while in the background:
  never read frame rates, and be wary of timing tests, from there.
- **The camera is the player's** (the human's ruling, Nov 12: "do not take the camera out of user's control" unless a
  major story beat is taking place; "least possible pre-scripted or forced events"). An attack no longer cuts to the side
  view or stops his feet: `BeginExchange` only notes who attacks (`ac.Cut 1` brings the old per-attack cut back for
  comparison). Story beats cut with `CutToPair` or the director's shots. New gameplay must not take the view or the
  controls away; if a moment wants a composed frame, make the player's own action cause it.
- **Self-play takes no keys** (`-ACAutoPlay` disables hardware input): the test window opens in front of a person at
  the machine and their typing held the film (P, Escape). A stalled run with someone at the keyboard was this.
- **Other editors on this engine** (another session's probe project) block builds unless the build passes
  `-NoHotReloadFromIDE` (`tools/editor.ps1` does); the Live Coding guard is keyed on the engine's editor, not the project.
- **The wide frame** (story beats, and the old per-attack cut) never moves in for an obstacle: tall furniture covering a fighter is hidden for the shot, and a
  lifted wall takes what hangs on it. New tall set pieces need no tagging; walls still need `cutaway=True`.
- **What stops the player's camera** (set at play start in `UACCombatSubsystem::OnWorldBeginPlay`): rooms (walls,
  floors, lids), and furniture taller than 1.5 m through an unseen column from its foot to above camera height. Low
  furniture is passed through. `ac.StageWalls 1` is the first day's way (walls lifted, camera free), which the human
  saw as "the camera clips out". Under about a metre of arm the player is not drawn for his own camera. A fight's
  start mark needs four metres of clear floor behind it (arm 335 cm, 105 cm to the right, camera at 2.7 m). To find
  a camera fault, ask where it is: `scratchpad`-style probe of `player_camera_manager` plus actors within 1.2 m.
- **Never use the engine's movie player for a loading screen** (`GetMoviePlayer()->SetupLoadingScreen`): the packaged
  5.9 build crashed at launch inside it (render pass with no target). The editor never runs that path; only the
  packaged self-play shows it. A crash report from a package is offsets only: `python tools/symbolize.py
  AsCharged/Binaries/Win64/AsCharged-Win64-Shipping.exe <offsets>` names them (same build's PDB).
- **The words are in `AsCharged/SCRIPT.md`** (second draft, Nov 12 evening). The human reads a draft before it is
  voiced. No narration that explains the theme to the player; the court speaks like a court; people use contractions.
- **Generated props** come in as manifests from the second session (`Handoff/props/manifest_generated*.json`), are
  imported with `import_assets.py --only furniture` and placed in `make_sets.py` with `prop(...)`, each with a box
  fallback. Do not import while a package cooks. Re-importing a GLB (`bReplaceExisting`) keeps the material instances of the first
  import: a changed colour in the file does not arrive; set `BaseColorFactor` on the instance or delete it first. Zip was 535 MB on Nov 12 evening; the limit is 1 GB.
- **How the game starts** (ACLaunch.cpp, since Nov 12 night; the human's plan from here is to work through the game
  in order, start first, one thing finished at a time). The first map is `L_Boot` (`make_boot.py`; game mode
  `AACBootMode` by map name in DefaultEngine.ini): nearly empty, world rendering off, it shows the cards while
  `L_Main` loads behind them, then the title, then travels. On `L_Main` the director prepares under the title
  (`WarmUpTick`: every set shown once behind the black, effects fired, until
  `FShaderPipelineCache::NumPrecompilesRemaining()` stays 0); the title's red rule is the progress bar; no key is
  taken until it is done. `ac.WarmUp 1` runs it in the editor. Every launch writes its timings to
  `Saved/PlayNotes/launch_last.txt` (seconds since process start, slowest frame per stage, pipelines made late).
  `AsCharged/Scripts/launch_watch.ps1` photographs the screen through a real launch. A true first-launch test needs
  the driver's shader cache cleared (`-clearPSODriverCache` wipes NVIDIA's cache for every game on the machine):
  ask the human first. The module is built without unity files (`bUseUnity = false`).
- **Splash cards carry no third-party marks.** Rule 15(d), read again on Nov 12 (rules last changed Nov 12, a
  giveaway section only): "Submissions may not feature any trademarks (including logos), except ... the Unreal
  Engine logo". The engine's logo additionally needs Epic's Trademark License Agreement accepted in the Dev
  Portal by the human and examples of use submitted (brand.epicgames.com). Tool makers are named in the entry
  form and the dev log, never on screen. Re-read Nov 15, 02:40, when he asked whether partners and the event's
  own makers are exempt: they are not; 15(d) has two exceptions only (the Unreal Engine logo, and UEFN's).
- **No brand names on screen** (Official Rules 15d: no trademarks in a submission, logos or words). The settings say
  "AI upscaling" and "variable refresh", never the vendors' names; the same goes for the submission video's text.
  The names belong in the entry form (Tools used) and the dev log.
- **Rules still to watch at submission:** the end card's credit line and the team name are the human's to set;
  the timing readout is off by default now. Fonts: Cinzel and Courier Prime (SIL OFL) are files in
  `AsCharged/Content/Fonts` with their licences, used through the faces `Carved`, `CarvedBold`, `Typed`, `TypedBold`,
  `TypedItalic` of `AACHUD::TypeAt`. Since Nov 12 the human no longer needs to approve downloads (purchases still need a yes).

## From the old rulebook: the Official Rules as read on Nov 11, and the coaching notes (kept for reference)
## Read from the Official Rules PDF on 2026-11-11 (last updated Nov 5)
- 15(c): sourced assets "will not be reviewed or scored"; AI-generated content is not a sourced
  asset. So library audio or Fab meshes earn nothing on Audio/Visuals. Generate or make what we
  want scored.
- 2: "Entrants are not permitted to submit a Submission more than once." Test uploads on the
  user's own itch.io page; submit to the jam exactly once, when final.
- 1(b): UE entries "must be packaged for Windows". The rules do not name a build configuration;
  Shipping is our choice. The jam page's "(development build)" bracket sits after iOS.
- 7(h): scripts and prompt libraries may be prepared early, and Epic "may ask Entrants to provide
  these materials, or their version control history". Keep every pre-jam script in this repo.
- 8: no depiction of "any illegal activity or substance", nothing unsuitable for age 13+.
- 9: Ambition is "scored on the Submission itself"; disclosed AI use is context only. Ties are
  broken by double weight on Fun Factor.

## Coaching — what raises the score (judged 1–5 each)
Ambition/innovation · Theme · Fun · Gameplay · Visuals · Level design & progression · Audio.
- Scope small, finish, then polish. A complete 5–10 minute experience beats a broken big one.
- Prompt the user about the criteria that usually get neglected: **audio** (SFX on every
  interaction + music), **progression** (clear start, rising challenge, an ending), and
  **onboarding** (player understands the goal within 30 s).
- Ambition angle: use AI where it shows (e.g. a mechanic that couldn't be built in 4 days
  otherwise), not just for asset generation.
- Prize targets: Best Overall UE, **Solo Driver** (solo entrant), **Glass Box** (dev log),
  Render Royalty (+ NVIDIA RTX Award via DLSS 4.5 / NvRTX on the user's RTX 4090).
  A winner can take only one modifier prize, but entering several costs nothing.
- List Rodin (Hyper3D) in tools used if any Rodin asset ships — winners who used Rodin
  split a $10k cash pool.
- Glass Box: append to `DEVLOG.md` as work happens (decisions, prompts, screenshots,
  what AI did vs. what the human did, problems and fixes). Don't reconstruct it at the end.
- Daily livestream 11 AM PT / 2 PM ET — mention it if relevant tips might help.


## From the old rulebook: the bar (the human's review of Nov 12, and the rules it made)
He watched a complete self-play and found the models and sets "abysmal", the gameplay "god awful", player agency
"non existent", the animation not showable, no art style, held objects beside the hands, and the whole thing
"optimised best to played by you". He was right. The causes were process, and they are rules now:
- **One minute to finished quality before anything is widened.** The first day built the whole film at placeholder
  quality and nothing in it was good. A change is rolled out to other scenes only after the slice passes.
- **A person plays before anything is called good.** Self-play proves that the build runs and nothing more. Ask the
  human for ten minutes of play at each gate; a picture or a bot is not a playtest.
- **Look close and look at motion.** Every hand, held object and face gets a close-up frame (`Scripts/watch.py
  --far 135 --lens 48`); motion is judged on frame sequences or measured, never on one wide still.
- **Generators, capture and libraries before hand-building.** Models from Rodin (image-guided, the high tier), motion
  from capture, libraries and text-to-motion, shading from the engine's own systems. Claude directs, checks and
  integrates. "One attempt, look, decide" still holds, and then the next informed attempt: iterate to the bar.
- **The player acts.** Free movement, a camera that is his, attacks he chooses, enemies that answer. A scene in which
  the only verb is "press on time" is not gameplay here. Composed camera angles are for story beats; he likes those
  (the judge, the accused, the roof).
- **`fallback-nov12-complete`** (git tag) is the build of last resort: title to end card, packaged and self-played.

