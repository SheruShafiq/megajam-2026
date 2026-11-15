# Packaging, performance and stability for a small UE5 Windows Shipping game

Scope note: this pass used about 15 tool calls (the researcher brief's cap), so some subjects have thin coverage. Where a search result came back without the answer I list it under Gaps and do not fill it from memory. Engine versions are stated per fact. Epic's PSO precaching and incremental GC pages were fetched and are headed "UE 5.9" in their extraction; Tom Looman's guide is written for 5.3 and updated for 5.6+.

Project facts checked read-only: `AsCharged/Config/DefaultEngine.ini` sets `DefaultGraphicsRHI=DefaultGraphicsRHI_DX12`, `r.RayTracing=True`, `r.Lumen.HardwareRayTracing=True`, `r.RayTracing.RayTracingProxies.ProjectEnabled=True`, `r.Shadow.Virtual.Enable=1`, `r.Lumen.TraceMeshSDFs=0`. The grep found no `r.PSOPrecache*`, `r.ShaderPipelineCache*`, `r.Streaming*`, GC settings or `[CrashReportClient]` keys in Config (the grep pattern was narrow, so verify by eye in the file).

## First-run hitches: PSO precaching, bundled PSO caches, loading screen, GC, streaming

### Takeaway
UE 5.9 has PSO precaching on by default and it needs no bundled cache, but Epic and community testing say it is not complete, so a bundled cache recorded with `-logPSO` is the belt-and-braces step. Keep a loading screen up until `FShaderPipelineCache::NumPrecompilesRemaining()` is zero, and always test with `-clearPSODriverCache`. Cost: precaching check about 30 min; a full bundled-cache pass about 2 to 4 hours; double that here.

### Cited Findings
- Precaching defaults (Epic doc, UE 5.9): `r.PSOPrecaching` enabled (also needs the RHI flag `GRHISupportsPSOPrecaching`); `r.PSOPrecache.Components` enabled; `r.PSOPrecache.Resources` disabled; `r.PSOPrecache.ProxyCreationWhenPSOReady` enabled (delays proxy creation until PSOs compile); `r.PSOPrecache.ProxyCreationDelayStrategy` 0 (skip draw until ready; 1 = use engine default material meanwhile; landscape cannot use the default-material fallback); `r.PSOPrecache.GlobalShaders` enabled; `r.PSOPrecaching.WaitForHighPriorityRequestsOnly` disabled — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Compile threads (UE 5.9): `r.pso.PrecompileThreadPoolPercentOfHardwareThreads` 75, `r.pso.PrecompileThreadPoolSizeMin` 2, `r.pso.PrecompileThreadPoolSizeMax` unbounded; setting size or percent turns the pool on, otherwise regular background tasks are used. Each compiling thread can use about 2 GB, so cap `r.pso.PrecompileThreadPoolSizeMax` on high-core low-RAM PCs; 75% of threads during play can cost minor frame drops — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Validation and tracking: `r.PSOPrecache.Validation` 0 off, 1 lightweight counts "safe for shipping", 2 detailed logging; `r.PSO.RuntimeCreationHitchThreshold` 20 ms; `stat PSOPrecache` on screen; Unreal Insights timers "PSOPrecache: Missed" and "PSOPrecache: Too Late"; log lines "PSO PRECACHING MISS" — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Test switches (Epic, UE 5.9): `-clearPSODriverCache` for first-run testing and every smoothness test (the driver cache masks hitches); `-corelimit=n` and `-processaffinity=n` approximate a consumer CPU — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Loading screen (Epic, UE 5.9): keep it up until `FShaderPipelineCache::NumPrecompilesRemaining()` returns zero; Epic estimates an initial compile with an empty driver cache at under a minute on medium CPUs — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Bundled cache workflow (Tom Looman, written for 5.3, updated 5.6+):
  - DefaultEngine.ini: `[DevOptions.Shaders] NeedsShaderStableKeys=true`; `[/Script/Engine.RendererSettings]` with `r.ShaderPipelineCache.Enabled=1`, `r.ShaderPipelineCache.ExcludePrecachePSO=1` (record only what precaching cannot cover), `r.PSOPrecache.Validation=2`, `r.PSOPrecaching=1`, `r.PSOPrecache.ProxyCreationWhenPSOReady=1`. Optional `r.ShaderPipelineCache.StartupMode=2` (background compile at start-up) and `r.PSOPrecache.Validation.TrackMinimalPSOs=1`.
  - DefaultGame.ini: `[/Script/UnrealEd.ProjectPackagingSettings] bShareMaterialShaderCode=True`, `bSharedMaterialNativeLibraries=True`.
  - Cook once; copy the two SM6 `.shk` files (`ShaderStableInfo-<Project>-PCD3D_SM6.shk` and `ShaderStableInfo-Global-PCD3D_SM6.shk`) from `Saved\Cooked\Windows\<Project>\Metadata\PipelineCaches` to a folder; do not also copy SM5 files (author saw a crash in conversion).
  - Run the packaged game with `-logPSO -clearPSODriverCache`, play all content across scalability levels, quit; take the `*.rec.upipelinecache` files from `Build/Windows/PipelineCaches/`.
  - Convert: `UnrealEditor-Cmd.exe -run=ShaderPipelineCacheTools expand <dir>\*.rec.upipelinecache <dir>\*.shk <dir>\PSO_<Project>_PCD3D_SM6.spc`; copy the `.spc` into `Build/Windows/PipelineCaches/`; re-package.
  - Verify: Unreal Insights with `-trace=default -clearPSODriverCache`; the log shows "FShaderPipelineCache starting pipeline cache ... enqueued N tasks".
  - `r.ShaderPipelineCache.SetBatchMode` takes `pause`, `fast` (loading screens), `background`, `precompile`.
  - Bundled PSOs compile at boot, so loading straight into the level may not finish them in time; boot through a menu first.
  - Source: [Tom Looman](https://tomlooman.com/unreal-engine-psocaching/)
- Looman also reports precaching alone was not 100% hitch-free in his sample (decal components in 5.3; precaching for decals added in 5.6), and that an NVIDIA driver change (2 Sept 2025) broke `-clearPSODriverCache`, fixed in UE 5.6 — [Tom Looman](https://tomlooman.com/unreal-engine-psocaching/)
- A UE 5.7.3 D3D12 SM6 forum thread is titled as reporting PSO cache pipeline, compute PSO bundling and late PSO hitches on PC (content not read) — [Epic forum](https://forums.unrealengine.com/t/ue-5-7-3-d3d12-sm6-pso-cache-pipeline-compute-pso-bundling-and-late-pso-hitches-on-pc/2745197)
- A forum poster reports the full precache settings use about 3.6 GB of main memory versus about 2.8 GB without (unverified, one poster) — [Epic forum search result](https://forums.unrealengine.com/t/pso/2654173)
- Incremental GC (Epic doc, UE 5.9): experimental, "use caution when shipping with it". Set under `[ConsoleVariables]`: `gc.AllowIncrementalReachability=1`, `gc.AllowIncrementalGather=1`, `gc.IncrementalReachabilityTimeLimit=0.002`. Every `UPROPERTY` must be a `TObjectPtr`, not a raw pointer; it may overrun its time limit; not fully thread safe; Epic recommends single-threaded builds such as dedicated servers. Debug cvars `gc.VerifyNoUnreachableObjects`, `gc.ContinuousIncrementalGC` — [Epic: Incremental GC](https://dev.epicgames.com/documentation/en-us/unreal-engine/incremental-garbage-collection-in-unreal-engine)
- A staff reply (older thread) says incremental gather was validated only on a server target with no plan for a regular game target; a user crashed with it enabled — [Epic forum](https://forums.unrealengine.com/t/crash-in-garbage-colleciton-with-incrementalgather-enabled/2707623). A bug entry targets a 5.9 fix about a packaged-build warning when incremental reachability is on — [UE-223522 listing](https://issues.unrealengine.com/issue/UE-223522) (title only; not read)
- Purge interval (forum, anecdotal): raising `gc.TimeBetweenPurgingPendingKillObjects` from 30 to 120 s made hitches rarer but larger (about 50 to 62 ms); default said to be 60 s — [Epic forum](https://forums.unrealengine.com/t/gc-reachabilityanalysis/2675299)

### Inferences
- With precaching defaults already on in 5.9, the cheapest meaningful step is a measured run: package, run with `-clearPSODriverCache`, `r.PSOPrecache.Validation=1`, `stat PSOPrecache`, and count Missed and Too Late before deciding whether a bundled cache is worth hours.
- For a linear film-style game, a deliberate "warm-up" (play every beat's materials and Niagara systems once behind a loading screen, or boot via menu while `NumPrecompilesRemaining()` > 0) is likely a better use of the last day than the full `-logPSO` pipeline.
- Do not enable incremental GC on the last day: Epic marks it experimental and recommends server targets, and the project has had a layout-change crash already. A cheaper, safe alternative is a forced `GEngine->ForceGarbageCollection(true)` at a beat boundary or loading screen (standard engine API; not re-verified in this pass).
- A 20 ms hitch threshold in Epic's variable (`r.PSO.RuntimeCreationHitchThreshold`) means short hitches will not be flagged; lower it while measuring.

### Gaps
- Texture streaming and virtual texture pop-in on a cold start: no sourced guidance found (`r.Streaming.PoolSize`, `r.Streaming.LimitPoolSizeToVRAM`, `r.VT.*`, `FStreamingManager` flush on load). One forum result mentions `r.Streaming.LimitPoolSizeToVRAM=1` only anecdotally.
- Async loading, soft-reference preloading, Asset Manager and level streaming versus one map: not researched in this pass.
- Defaults of `r.ShaderPipelineCache.*` by version beyond what is quoted above: not found.
- Advanced Shader Delivery (mentioned by Looman for 5.8.4+) not researched.

## Packaging settings: Shipping vs Development, IoStore/pak, Oodle, size, prerequisites, DX12/DX11, ray-tracing detection

### Takeaway
Shipping removes logging by default and ships without the crash reporter client unless asked; the redistributable prerequisites installer is a project packaging option, and Lumen hardware ray tracing needs SM6. Runtime ray-tracing detection and a DX11/software-Lumen fallback were not documented in the sources found.

### Cited Findings
- Logging: Shipping defines `NO_LOGGING=1` so `UE_LOG` is a no-op for most verbosity; a target flag `bUseLoggingInShipping` re-enables it, but on a launcher-installed engine this needs `bOverrideBuildEnvironment` and reports of linker errors or still no log exist. Even if enabled the log is under `%LOCALAPPDATA%` — [bugnet.io guide](https://bugnet.io/blog/how-to-capture-console-logs-in-unreal-shipping-builds) and [forum thread](https://forums.unrealengine.com/t/allow-logs-of-package-exe-packaged-from-editor/2253420) (third-party; check against the engine's `Build.cs`/`Target.cs` docs)
- Prerequisites: packaging option "Include app-local prerequisites" under Project Settings, Packaging, Prerequisites (UE 5.7 thread); installers sit in `Engine/Extras/Redist/en-us`; they cover the Visual C++ 2015-2022 redistributable. A UE 5.7 thread reports prerequisites not being included, and a 5.4 report says the packaged exe still needed a redistributable on clean machines — [UE 5.7 thread](https://forums.unrealengine.com/t/unreal-5-7-not-including-prerequisites/2704561), [Epic hardware/software specs](https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine)
- Lumen hardware ray tracing requires SM6 enabled in Project Settings (current Epic spec page) — [Epic specs](https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine)
- A UE 5.5.4 report: packaged build failed to detect DirectX 12 after upgrading from 5.4 — [Epic forum](https://forums.unrealengine.com/t/unreal-5-5-packaged-build-does-not-detect-directx12/2618837) (content not read)
- Packaged builds exclude the Crash Reporter Client by default (enable in Project Settings, Packaging, Advanced); as of UE 5.4 Epic receives no reports from packaged builds — [Epic crash reporting](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) via search summary
- Command-line options set in the editor may not carry into a packaged build; only the stage command line is packaged — forum remark in [Epic forum](https://forums.unrealengine.com/t/launching-automation-test-outside-of-the-editor-on-a-packaged-build/257877)
- A UE 5.7.4 packaged-build report describes GPU page faults inside Lumen hardware ray tracing and VSM when skeletal meshes spawn and despawn during world streaming — [Epic forum](https://forums.unrealengine.com/t/gpu-crash-pagefault-mmu-fault-in-lumen-hwrt-and-vsm-on-dynamic-skeletal-mesh-despawn-world-streaming/2743689). Relevant to "things vanish with ray tracing on".

### Inferences
- Include the prerequisites installer: it is small and the cost of a missing VC++ runtime on a judge's PC is a silent failure. Verify by running the zip on a machine with no engine and no Visual Studio (a fresh Windows Sandbox or VM).
- Because the game already sets `r.RayTracing=True` and hardware Lumen in DefaultEngine.ini, a PC without ray tracing hardware needs a start-up check and a software-Lumen switch; the exact API (for example `IsRayTracingEnabled()` / `GRHISupportsRayTracing`) was not verified here. Treat as to do: read engine source `RHI` headers in the installed engine.

### Gaps
- Not found: Shipping-only differences list (ensure, cheat-protected cvars, `checkSlow`), pak vs IoStore options, Oodle compression settings, cooking-only-used-content and plugin exclusion for size, DX12-to-DX11 fallback, runtime ray-tracing detection API. All need engine documentation lookups.

## Settings at start-up: GameUserSettings, scalability, window mode, VSync, focus

### Takeaway
Not covered by any source retrieved in this pass.

### Cited Findings
- None.

### Inferences
- The project's own earlier crash on every window-mode change is the strongest local signal; a safe default is borderless windowed at the desktop resolution, set once, with no runtime change. Unverified suggestion.

### Gaps
- Entire subject unresearched: `UGameUserSettings` APIs, `r.SetRes`, hardware benchmark (`RunHardwareBenchmark`), ultrawide/4K/HDR/multi-monitor behaviour, hybrid graphics selection, VSync (`r.VSync`), frame cap (`t.MaxFPS`), DPI, audio device change, focus loss.

## Stability: crash causes, tooling, GPU crashes, logs

### Takeaway
For GPU crashes, Epic's page gives the exact switches and how to read breadcrumbs, DRED and Aftermath; ray-tracing tiling variables address TDR. CPU-side crash causes and Shipping crash capture are only partly covered.

### Cited Findings
- Recognise a GPU crash by `DXGI_ERROR_DEVICE_REMOVED` in the log and ignore the CPU callstack; the reason code (for example `DXGI_ERROR_DEVICE_HUNG`) is separate and "not completely reliable"; `DXGI_ERROR_DEVICE_RESET` usually means another application caused it; `E_OUTOFMEMORY` and `E_INVALIDARG` are different problems — [Epic: Dealing with a GPU crash](https://dev.epicgames.com/documentation/en-us/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine)
- Switches and cvars (same page): `-gpubreadcrumbs` / `r.GPUCrashDebugging.Breadcrumbs`; `-dred` / `r.D3D12.DRED` (full, large cost); `-lightdred` / `r.D3D12.LightweightDRED`; `-nvaftermath` / `r.GPUCrashDebugging.Aftermath`; `-gpucrashdebugging` / `r.GPUCrashDebugging=1` for all; `-nogpucrashdebugging` for none. Command line overrides cvars. Breadcrumbs and lightweight DRED are on by default only in Debug and Development builds; full DRED off everywhere; Aftermath has no cost and is on for supported GPUs
- Reading breadcrumbs: `[GPUBreadCrumb]` lines; `[Active]` items are the suspects, `[Finished]` and `[Not started]` are not; DRED: commands after the `LAST COMPLETED` marker are suspects. Page faults: enable `D3D12.TrackAllAllocations`; a matched recently freed resource means it was released while the GPU still used it; a matched active resource means eviction or unmapped tiled pages
- Aftermath dump: log line "Writing Aftermath dump to:" gives a `.nv-gpudmp` file in `Saved/Logs`, opened in NVIDIA Nsight Graphics
- Ray tracing TDR: `r.RayTracing.GlobalIllumination.RenderTileSize` and `r.RayTracing.Reflections.RenderTileSize` above 0 split work into N by N tiles, each a separate command buffer; default Windows TDR is 2 s; `TdrDelay` and `TdrDdiDelay` registry keys under `HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers` can be raised but that is a player-machine change, not usable for a judge's PC
- Epic forum reports: Aftermath dump writing times out in standalone cooked builds, with breadcrumbs pointing at ray tracing work — [forum](https://forums.unrealengine.com/t/aftermath-gpu-crash-hang-dumps-failing-on-standalone-cooked-builds/2738007); recurring DXGI_ERROR_DEVICE_HUNG in packaged builds, some linked to DLSS or DLSS-G (anecdotal) — same search; a NVIDIA forum post reports a packaged game crashing at launch with frame generation enabled — [NVIDIA forum](https://forums.developer.nvidia.com/t/enabling-dlss-g-crashes-packaged-game-at-launch/322448)
- Crash files for a packaged game go in `%LOCALAPPDATA%\<Project>\Saved\Crashes` (CrashContext.runtime-xml, UEMinidump.dmp, log); the Crash Reporter Client is not included by default; endpoint set by `DataRouterUrl` in `[CrashReportClient]` — [bugnet.io](https://bugnet.io/blog/unreal-engine-crash-report-client-explained) and [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) (search summaries; third-party blog partly)
- VRAM: "Out of video memory" crashes in UE 5.6 to 5.8 on projects using Nanite, Lumen and VSM, sometimes with VRAM free (anecdotal); users reduced Lumen surface cache, reflection resolution, VSM physical pages — [UE 5.8 thread](https://forums.unrealengine.com/t/d3d12-5-8-out-of-video-memory-crash-with-vram-and-ram-free/2731382), [5.6.0 thread](https://forums.unrealengine.com/t/a-lot-of-out-of-video-memory-crashes-on-5-6-0/2651528)
- Incremental GC doc says raw pointers in `UPROPERTY` can cause early collection under that mode — [Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/incremental-garbage-collection-in-unreal-engine)

### Inferences
- For a package that fails on a stranger's PC, add `-gpucrashdebugging` as a documented start-up flag for testers and have them send the log; Aftermath dumps may not be written in cooked builds, but breadcrumbs reached the log in the forum case.
- With hardware ray tracing and VSM both reported in packaged GPU page faults when skeletal meshes spawn and despawn, a "vanishing things" hunt should test a run with `r.RayTracing.Geometry.*`/skeletal-in-RT off versus on in a packaged build. Specific cvar names not verified.
- A safe-mode (relaunch with ray tracing off after an unclean exit) is a design suggestion, not a sourced engine feature; implement by writing a marker file at start-up and deleting it on clean exit.

### Gaps
- Not covered: the CPU-side crash list (dangling UObject pointers, timers/delegates outliving objects, teardown order, async callbacks, null world in constructors), sanitizers, stomp allocator (`-stompmalloc`), GC verification cvars beyond `gc.VerifyNoUnreachableObjects`, symbols for Shipping PDBs, `bAgreeToCrashUpload`.

## Performance on 8 GB RTX cards: costs, profiling, upscalers, latency

### Takeaway
Little sourced here: only the VRAM-crash threads and the DLSS plugin overview. Profiling commands and Lumen/VSM/Niagara cost numbers were not retrieved.

### Cited Findings
- DLSS 4.5 reaches UE through NVIDIA's DLSS plugin: Super Resolution, DLAA, Ray Reconstruction, Multi Frame Generation, Reflex Low Latency, Image Scaling; plugin package page says last updated July 2026 with Streamline 2.11.1 and NGX 310.6.0; DLSS 4 supports RTX 20 series onwards with feature limits on older cards — [NVIDIA DLSS page](https://developer.nvidia.com/rtx/dlss) and [80.lv](https://80.lv/articles/nvidia-s-dlss-4-is-now-available-for-unreal-engine-5) (search summaries)
- Unreal Insights marks PSO misses ("PSOPrecache: Missed", "Too Late") and shows PSO runtime hitches — [Epic: PSO Precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine)
- Epic's page notes `r.RayTracing.*.RenderTileSize` trades single huge dispatches for tiles — [Epic GPU crash page](https://dev.epicgames.com/documentation/en-us/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine)

### Inferences
- Local data point: the project already measured a hit-lighting mode costing too much in a packaged build (comment in DefaultEngine.ini lines 13-14), so keep measuring in the package rather than the editor.

### Gaps
- Not researched: `stat unit/gpu/rhi`, `ProfileGPU`, `stat unitgraph`, Insights capture switches, Lumen/VSM cost tables, top console variables for frame time, streaming pool values, TSR vs FSR choice, Reflex cvars (for example `r.Streamline.Reflex.*`, `r.NGX.*`), frame pacing.

## Media playback in a package (Bink, Electra, WMF)

### Takeaway
All hits are forum reports of packaging problems: Bink needs raw `.bk2` files in a physical `Content/Movies` folder and breaks when movies go into pak or Zen store; Electra cannot serve the early start-up movie path.

### Cited Findings
- On 5.6 a poster says Electra lacks the streamer interface the default game movie player needs for early-init movies, and that Bink expects raw files in Movies and fails if they are packed in a pak — [Epic forum](https://forums.unrealengine.com/t/how-are-you-supposed-to-play-a-video-file-on-5-6-electra-bink-something-else/2721998)
- UE 5.7.3: `.bk2` files present in the packaged Movies folder but Bink failed to play them when using Bak/pak files; loose files worked — [Epic forum](https://forums.unrealengine.com/t/bink-media-player-crashes-in-packaged-version-ue-5-7-3/2702849) and [another](https://forums.unrealengine.com/t/cant-get-bink-videos-to-run-on-packaged-build-ue5-7/2730881)
- UE 5.6.1 and 5.7: with "Use Zen Server as cooked output store" the Movies folder was missing from the output and Bink movies failed — [5.6.1 thread](https://forums.unrealengine.com/t/bink-movies-not-found-when-use-zen-server-as-cooked-output-store-is-enabled/2667141), [5.7 thread](https://forums.unrealengine.com/t/bink-files-are-excluded-from-build-when-zenstore-is-enabled-in-5-7/2849864)
- Epic's Bink docs say place movies in `Content/Movies` so they are copied to the build — [Epic Bink doc](https://dev.epicgames.com/documentation/unreal-engine/bink-video-for-unreal-engine)
- Anecdote: a UE 5.3 user fixed a Shipping playback failure by changing a clip from 30 to 24 fps — [Epic forum](https://forums.unrealengine.com/t/video-doesnt-play-in-packed-build-on-different-computer/458623)

### Inferences
- Since the judge clips are central, a clean-folder packaged test that actually plays each clip is mandatory; check the cooked Movies folder exists in the staged output and that Zen store is off for the cook. Which player (Electra vs Bink vs WMF) the project uses is not checked here.

### Gaps
- No source on which codecs work without codec packs under WMF, nor a firm 5.9 Electra recommendation.

## Input, save data and config isolation

### Takeaway
Not covered by sources retrieved. One related fact: packaged crash and log output sit in `%LOCALAPPDATA%\<Project>\Saved`.

### Cited Findings
- Packaged game's `Saved\Crashes` lives under `%LOCALAPPDATA%\<Project>` — [bugnet.io](https://bugnet.io/blog/unreal-engine-crash-report-client-explained)

### Inferences
- Unverified suggestion: a clean-folder test should delete `%LOCALAPPDATA%\<Project>\Saved` (config, logs, saves) before each run.

### Gaps
- Enhanced Input in C++, device-following prompts, raw mouse, remote desktop absolute mouse, `-userdir`/custom Saved location: not researched.

## Testing a package without a person

### Takeaway
Gauntlet's `RunUnreal` is the documented route for packaged builds; plain `-ExecCmds` automation is version-dependent. `-deterministic` and `-fps` not found in docs.

### Cited Findings
- Gauntlet packaged-build example: `RunUAT.bat RunUnreal -test=UE.TargetAutomation -runtest=<name> -project=<path to uproject> -build=<path to packaged game>` — [Epic: Running Gauntlet tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/running-gauntlet-tests-in-unreal-engine) (via search summary)
- Forum users combine `-unattended -nosound -nullrhi` with Gauntlet against a packaged build; `-ExecCmds="Automation RunTests ..."` worked in the editor for some and failed on newer versions — [forum](https://forums.unrealengine.com/t/run-automated-testing-from-command-line/294995)
- Gauntlet not starting automation tests of a packaged game is a reported problem — [forum](https://forums.unrealengine.com/t/gauntlet-not-starting-automation-tests-of-packaged-game/2564585)
- Test hygiene for PSO tests: `-clearPSODriverCache`, `-corelimit`, Unreal Insights `-trace=default` — [Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine), [Looman](https://tomlooman.com/unreal-engine-psocaching/)

### Inferences
- The project already has an unattended self-play route; the missing piece is asserting something (log marker at end card, frame-time percentile, clip played) rather than adding Gauntlet. Adding Gauntlet on the last day is "new machinery" per the project rules and likely poor value.

### Gaps
- Not researched: SmartScreen and antivirus behaviour, non-ASCII user names, long paths, zip tools, `-benchmark` semantics, screenshot capture.

## Preview-engine risk and build engineering habits

### Takeaway
Little sourced. Evidence of version-specific packaging regressions is recurrent in forum threads (5.5.4 DX12 detection, 5.6.1 and 5.7 Zen/Bink, 5.7.3 PSO and Bink issues, 5.9 GC fix targeted), which supports hedging with a known-good fallback build.

### Cited Findings
- Version-specific packaging regressions appear in: [5.5.4 DX12 detection](https://forums.unrealengine.com/t/unreal-5-5-packaged-build-does-not-detect-directx12/2618837), [5.6.1 Zen/Bink](https://forums.unrealengine.com/t/bink-movies-not-found-when-use-zen-server-as-cooked-output-store-is-enabled/2667141), [5.7 prerequisites](https://forums.unrealengine.com/t/unreal-5-7-not-including-prerequisites/2704561)

### Inferences
- The project's tag `fallback-nov12-complete` is the right hedge; also keep the last packaged zip that passed a clean-folder run, and stamp every build with a visible version string (git hash and date) on the title or HUD so a tester can name the build. Suggestion, unsourced.

### Gaps
- Unity builds, Live Coding limits, hot reload, module structure, Test configuration, versioning: not researched.

## Known unknowns to resolve next (priority for the last day)
1. Run a packaged test with `-clearPSODriverCache -gpucrashdebugging` and read `stat PSOPrecache` (Validation=1) — hours, prevents first-run hitches and gives breadcrumbs.
2. Confirm movie files are in the staged Movies folder as loose files and Zen cooked store is off — 30 min, prevents the judge clips failing only in the package.
3. Confirm prerequisites option is on and test on a machine without Visual Studio — 1 hour.
4. Check the runtime ray-tracing support check in the engine source and add a safe fallback — 2 to 4 hours (estimate).


---

# Pass 2

Pass 2 authority: the installed engine on disk, `C:\Program Files\Epic Games\UE_5.9` (Build.version: 5.9.0, changelist 60351404, IsPromotedBuild 1, branch ++UE5+Release-5.9; found from the default `-Engine` in `tools/package.ps1`). Engine facts below were read from its Config/*.ini and Source/*. Files are cited as a path or as the cvar name. The web search budget ran out late in pass 1; pass 2 uses disk sources plus a few page fetches. Pass-1 corrections are marked CORRECTION.

## P2-A. The project's own configuration, read in full (read-only)

Files read: `AsCharged/Config/DefaultEngine.ini` (56 lines), `DefaultGame.ini` (35), `DefaultInput.ini` (91), `DefaultEditorSettings.ini` (2), `DefaultEditorPerProjectUserSettings.ini` (2), `AsCharged/AsCharged.uproject`, `AsCharged/Source/AsCharged.Target.cs`, `AsChargedEditor.Target.cs`, `AsCharged/Source/AsCharged/AsCharged.Build.cs`, `tools/package.ps1`, `tools/smoke.ps1`, `AsCharged/Scripts/selfplay.ps1`, `tools/editor.ps1` (header only), `tools/symbolize.py` (header). There is no DefaultScalability.ini, DefaultDeviceProfiles.ini, DefaultGameUserSettings.ini or `[CrashReportClient]` section.

### What is set (file:line)
- DefaultEngine.ini:2 `r.ReflectionMethod=1`, :4 `r.DynamicGlobalIlluminationMethod=1` (Lumen for both); :3 `r.GenerateMeshDistanceFields=True`; :5 `r.Lumen.TraceMeshSDFs=0` (software Lumen traces the coarse global SDF only); :6 `r.Shadow.Virtual.Enable=1`; :8 `r.AllowStaticLighting=False`; :9 `r.SkinCache.CompileShaders=True`; :10 `r.RayTracing=True`; :12 `r.Lumen.HardwareRayTracing=True`; :15 `r.RayTracing.RayTracingProxies.ProjectEnabled=True`; :16-17 `r.Substrate=True`, `r.Substrate.ProjectGBufferFormat=0`.
- DefaultEngine.ini:20 `DefaultGraphicsRHI_DX12`; :21-22 D3D12 targeted formats: SM5 removed, SM6 only; :23-24 D3D11 targeted SM5 (remove and re-add, net SM5); :27-31 HardwareTargeting Desktop / Maximum.
- DefaultEngine.ini:50 `GameDefaultMap=/Game/Maps/L_Boot`; :48 game mode; :51 map-prefix game mode for `L_Boot`.
- DefaultEngine.ini:56 `[Audio] UnfocusedVolumeMultiplier=1.0` (sound continues when unfocused; the engine reads this key, see the message at AudioDevice.cpp:4838).
- DefaultEngine.ini:34-45 `[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]` with a `SecurityToken` (:36), `bIncludeInShipping=False` (:37).
- DefaultGame.ini:5 `ProjectVersion=1.0.0.0`; :9 `BuildConfiguration=PPBC_Shipping`; :10-11 `IncludePrerequisites=True`, `IncludeAppLocalPrerequisites=True`; :13-14 MapsToCook L_Boot and L_Main; :15-21 DirectoriesToAlwaysCook (Characters, Audio, Props, Look, FX, Anim, Charge); :24-33 DirectoriesToNeverCook (older bodies, retarget rigs); :35 `DirectoriesToAlwaysStageAsNonUFS Fonts`.
- DefaultInput.ini:64-65 `bAltEnterTogglesFullscreen=True`, `bF11TogglesFullscreen=True`; :67 `bEnableMouseSmoothing=True`; :69 `bCaptureMouseOnLaunch=True`; :73 `bShouldFlushPressedKeysOnViewportFocusLost=True`; :81-82 `DefaultViewportMouseCaptureMode=CapturePermanently_IncludingInitialMouseDown`, `DefaultViewportMouseLockMode=LockAlways`; :86-87 Enhanced Input player-input and component classes; :89-90 console key Tilde.
- AsCharged.uproject: engine association is the installed-build GUID; one runtime module; plugins ModelingToolsEditorMode, ModelContextProtocol, AllToolsets are `TargetAllowList: Editor` (not in the game); `AgentLook` (:38-41) has no allow-list; `DLSS` `Optional: true` (:42-46).
- AsCharged.Build.cs:37 `bUseUnity = false`; :52-54 `AC_WITH_DLSS` is set only if the folder `AsCharged/Plugins/DLSS` exists. Target.cs files set `BuildSettingsVersion.V8`, `Unreal5_9` include order, `bValidateFormatStrings = false`. No `bUseLoggingInShipping`, `bUseChecksInShipping`, `bAllowProfileGPUInShipping`, `bOverrideBuildEnvironment`.
- tools/package.ps1:71 `-pak -iostore -compressed`; :72 `-prereqs -applocaldirectory`; :74 `-nocompile -nocompileuat`; :78 `-nodebuginfo` unless `-KeepDebugInfo`; :29 `Config` may be Shipping, Development or Test; :118 zip entries use `/` and one top folder; :126-127 size check against 1,000,000,000 bytes (warning at 900,000,000).
- tools/smoke.ps1:44 launches `-windowed -ResX -ResY`; :69 checks `Saved\Crashes` newer than launch; no `-nosound`, `-RenderOffScreen`, `-unattended`.
- AsCharged/Scripts/selfplay.ps1:35 moves `%LOCALAPPDATA%\AsCharged\Saved\Config` aside so the run is a first launch (the benchmark path runs), and restores it afterwards; :42 `-windowed -ResX -ResY -ACAutoPlay -ACAutoShots -ACAutoQuit`.
- Packaged output on disk (`Packaged/AsCharged/Windows`): `Content/Paks` 512 MB (`AsCharged-Windows.ucas` 520 MB, `.utoc`, a small `.pak` 11.7 MB, `global.ucas`); exe `AsCharged-Win64-Shipping.exe` 175 MB; `Dev_AsCharged.zip` 693 MB; no `CrashReportClient.exe`; the package log says "zenstreaming=0".
- Inherited from the engine's `Config/BaseGame.ini` (not overridden by the project): `bUseIoStore=True`, `bUseZenStore=True` (:94-95), `bCompressed=True`, `PackageCompressionFormat=Oodle`, `PackageCompressionMethod=Kraken`, `PackageCompressionLevel_TestShipping=4`, `_Distribution=7` (:96-103), `bShareMaterialShaderCode=True` (:116), `IncludeCrashReporter=False` (:110).

### What is missing (nothing set; the engine default applies)
- No PSO settings: engine defaults are `r.PSOPrecaching=1` (PipelineStateCache.cpp:212), `r.PSOPrecache.ProxyCreationStrategy=1` (delay proxies; see P2-B), `r.ShaderPipelineCache.StartupMode=1`. The game already reads `PipelineStateCache::GetPSORuntimeCreationStats()` at `ACGameMode.cpp` EndPlay, which is the right measurement.
- No `[/Script/Engine.GarbageCollectionSettings]` override: engine value `gc.TimeBetweenPurgingPendingKillObjects=61.1` (BaseEngine.ini:1750), so a GC runs about every minute of game time in the package.
- No texture streaming overrides: `BaseGameUserSettings.ini` has `[TextureStreaming] PoolSizeVRAMPercentage=70`; scalability sets `r.Streaming.PoolSize` per level (see P2-D).
- No ray-tracing visibility settings: `r.RayTracing.Culling=3`, `Culling.Radius=30000`, `Culling.Angle=1`, `r.RayTracing.UseReferenceBasedResidency=true` are all engine defaults (see P2-B).
- No `[CrashReportClient]` keys, no `IncludeCrashReporter`, no `bUseLoggingInShipping`; a Shipping crash gives only the `Saved\Crashes` folder and no log (see P2-F).
- No visible build stamp: `ProjectVersion=1.0.0.0` has never changed (DefaultGame.ini:5).
- No `D3DRHIPreference` or `[RHI]` keys; no D3D11 provision beyond the engine's automatic fallback (see P2-I).

### What is risky (file:line, why)
1. DefaultEngine.ini:21-24: D3D12 compiled for SM6 only and D3D11 for SM5 only. The engine's automatic fallback chain (WindowsDynamicRHI.cpp, see P2-I) can land on D3D11 SM5, where the Lumen doc says software ray tracing needs DX12 SM6, so the picture there is a different look, not a mild degrade. Untested; measure with `-d3d11`.
2. DefaultInput.ini:64-65: Alt+Enter and F11 toggle fullscreen through the engine's own path. The Nov 13 crash was fixed in the settings page (ACSettings.cpp:739 defers the resize to the next frame), but the engine hotkeys do not pass through that deferral. Untested path: needs one packaged test with Alt+Enter and F11.
3. DefaultInput.ini:67 `bEnableMouseSmoothing=True`: check it is what the human set for the feel; verify against the default in the engine's `Config/BaseInput.ini` before the last build.
4. DefaultInput.ini:69, :81-82: permanent capture and `LockAlways` are right for play; under Remote Desktop the engine's raw-input simulation is compiled out of Shipping (P2-G), so mouse look can break for a judge on a remote session.
5. DefaultEngine.ini:36: a `SecurityToken` is committed. It is the Android file-server plugin's auto-generated token, `bIncludeInShipping=False`; low risk, but the project rule says no key in git.
6. DefaultGame.ini:10-11: both prerequisites switches are on; the package stages `vc_redist.x64.exe` (18.6 MB) and `vc_redist.arm64.exe` (11.8 MB, useless on x64). App-local VC DLLs are already in `Binaries/Win64` (concrt140, msvcp140*, vcruntime140*), so the x64 installer is belt and braces.
7. AsCharged.Build.cs:52-54: the DLSS code path exists only if `Plugins/DLSS` is on disk (not in git, per the Build.cs comment). A package made from a checkout without that folder builds and runs but silently loses DLSS. Verify the staged `Plugins/DLSS` folder in every release zip (present in the current one: `nvngx_dlss.dll` 58.8 MB, `nvngx_dlssd.dll` 28.6 MB).
8. AsCharged.uproject:38-41: `AgentLook` is an engine Experimental plugin (`Engine/Plugins/Experimental/AgentLook`) enabled for all targets, so its code is compiled into the Shipping exe (175 MB) and its `-LookViews` switch exists in the shipped game. Not harmful, but unnecessary in the entry; to restrict it, add a `TargetAllowList` and keep smoke tests on a Development or Test package.
9. tools/package.ps1:78 `-nodebuginfo`: no PDB in the zip, so a stranger's crash can be symbolised only against a PDB kept from that exact build. `tools/symbolize.py` reads the PDB in `AsCharged/Binaries/Win64`, which the next build overwrites. Keep a copy of the PDB beside every zip you upload.
10. tools/smoke.ps1: does not remove `%LOCALAPPDATA%\AsCharged\Saved\Config`, so a repeated smoke run is not a first launch (`FitPictureToMachine` only benchmarks when `GetLastGPUBenchmarkResult() < 0`). `selfplay.ps1` does clear it. Also `$CleanRoot` defaults to `%TEMP%\jam-smoke` (short ASCII path), so it cannot catch long-path or non-ASCII-name faults; add a deep folder with a non-ASCII name as a second root.
11. Code, GC risk: `ACDirector.cpp:425`, `:2267`, `:3453`; `ACPlayer.cpp:1490`, `:1531` hold `static UNiagaraSystem*` or `static UMaterialInterface*` from `LoadObject` with no `UPROPERTY`, no `AddToRoot` and no `TStrongObjectPtr`. After a GC with no other reference (a GC runs about every 61 s, BaseEngine.ini:1750) the object can be destroyed and the static becomes dangling. They are also synchronous loads on the game thread at first use, a hitch. Fix: preload into a `UPROPERTY() TObjectPtr<>` member of an owned object (as `ACCombatSubsystem.h:97-101` does), or `AddToRoot()` as `ACSoundBank.cpp:293` does. Cost 30-60 min. Failure prevented: a rare crash or an invisible effect after the first GC in the package.
12. Code: `ACFighter.cpp:136` calls `LoadObject` inside the `AACFighter` constructor (a CDO-time load). The project rule is to load in `BeginPlay`; the `FObjectFinder` lines 128-132 are the supported constructor form.
13. Fonts are staged as non-UFS plain files (DefaultGame.ini:35), which is fine; `Content/Splash/Splash.bmp` is staged non-UFS by the engine (Manifest_NonUFSFiles).

## P2-B. Things vanishing with ray tracing on: every documented cause found, with a package test for each

Verified in the engine source on disk unless a web source is named. For tests use the Test configuration (`tools/package.ps1 -Config Test`), which keeps the console and logs (Build.h: UE_BUILD_TEST has NO_LOGGING 0 and ALLOW_CONSOLE 1), or set the variable by ini and repackage Shipping.

1. Ray-tracing instance culling is on by default and culls by distance OR small angle in front of and behind the camera.
   - `r.RayTracing.Culling` default 3 (RayTracingInstanceCulling.cpp; the cvar's own help text says "0 ... (default)", which is wrong for this engine; the code value is 3). Mode 3 = "Culling by distance OR solid angle enabled. Cull objects in front and behind camera". `r.RayTracing.Culling.Radius` default 30000 (300 m). `r.RayTracing.Culling.Angle` default 1.0 degree. `r.RayTracing.Culling.UseMinDrawDistance` default 1.
   - Effect: small or far objects drop out of the ray-tracing scene, so Lumen hardware reflections and GI stop showing them. A forum user fixed translucent objects that disappeared by distance with `r.RayTracing.Culling 2` — [Epic forum](https://forums.unrealengine.com/t/objects-with-translucent-material-disappear/1279588) (UE 5.2, search summary).
   - Test: `r.RayTracing.Culling 0` (no culling) versus default, same camera, same beat. Ini form: `[SystemSettings] r.RayTracing.Culling=0`. The Lumen doc says the culling radius should match Lumen's max trace distance or a gap appears — [Epic Lumen doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine).
2. Reference-based residency of ray-tracing geometry: `r.RayTracing.UseReferenceBasedResidency` default true (RayTracingGeometryManager.cpp). Help: geometries are resident or evicted depending on whether they are referenced in the TLAS. Combined with culling (item 1), objects that leave the TLAS are evicted and must be rebuilt when they return, so they can appear late. An Epic staffer suggested `r.RayTracing.UseReferenceBasedResidency=0` as a test in a GPU-crash thread — [Epic forum](https://forums.unrealengine.com/t/gpu-crash-pagefault-mmu-fault-in-lumen-hwrt-and-vsm-on-dynamic-skeletal-mesh-despawn-world-streaming/2743689). Test: set 0 and watch for pop-in or a crash; it costs VRAM.
3. Ray-tracing acceleration-structure build budget: `r.RayTracing.Geometry.MaxBuiltPrimitivesPerFrame` default -1 (disabled, everything builds immediately); `r.RayTracing.Nanite.MaxBuiltPrimitivesPerFrame` default 8,388,608 triangles per frame (NaniteRayTracing.cpp). If a build budget is ever set, geometry waits in a pending queue (`PendingBuildPriorityBoostPerFrame` 0.001). Defaults here do not defer, so this is a low-probability cause.
4. Skeletal meshes are removed from the ray-tracing scene by the scalability level. `BaseScalability.ini` `[GlobalIlluminationQuality@1]` sets `r.RayTracing.Geometry.SkeletalMeshes=0` (line 372); levels 2 and 3 and Cine set 1 (lines 420, 469); level 0 turns diffuse indirect off (line 328). The project runs `RunHardwareBenchmark` on first launch (`ACGameMode.cpp:46-47`) and `ApplyHardwareBenchmarkResults`, which sets each quality group from the measurement; a laptop that benchmarks to GI quality 0 or 1 loses all skeletal meshes (the characters) from Lumen ray-traced reflections and GI, and `r.RayTracing.Scene.BuildMode` becomes 0 (lines 329, 371). The cvar help: 0: skeletal meshes not in the ray-tracing scene; 2: runtime-culled but cached (SkeletalMeshSceneProxy.cpp). Test: on the 4060 laptop, log `sg.GlobalIlluminationQuality` after a first launch and `r.RayTracing.Geometry.SkeletalMeshes`; force `-ACQuality=3` for comparison.
5. Same mechanism for static meshes and Nanite proxies: `r.RayTracing.Geometry.StaticMeshes` and `r.RayTracing.Geometry.NaniteProxies` default 1; value 2 = runtime culled from the RT scene but cached (StaticMeshSceneProxy.cpp, NaniteResources.cpp). Nothing in the project sets them. Test: print them at start-up.
6. Nanite meshes use the fallback mesh in hardware ray tracing: `r.RayTracing.Nanite.Mode` default 0 = fallback mesh (1 = streamed-out full mesh, 2 = CLAS). A Nanite mesh with a bad or decimated fallback shows holes, black blotches or missing pieces in reflections. Epic's Lumen doc: raise Fallback Relative Error to reduce self-intersection, and "Generate Ray Tracing Proxies" is the new-project default — [Epic Lumen doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine). The project turns the proxy setting on (DefaultEngine.ini:15). A forum report says a 5.7 regression appeared in the release only when that option was on (not in the preview) — [Epic forum](https://forums.unrealengine.com/t/raytracing-fallback-mesh-for-nanite-foliage/2743156) (search summary; not fetched). Epic staff advise Fallback Relative Error = 0 as the most robust fix, at a memory cost, plus `r.RayTracing.NormalBias` about 5 (default 0.1) for shadow artifacts — [Epic forum](https://forums.unrealengine.com/t/raytraced-shadows-are-incomplete-due-to-nanite-meshes-are-not-fully-streamed-yet/2700518) (UE 5.5). The project's props are made Nanite by `Scripts/nanite_props.py`, which sets only `enabled` (grep). Test: one prop with Fallback Relative Error 0, same scene, compare the reflection.
7. Holes while Nanite geometry is still streaming in: in the same UE 5.5 thread Epic says RT shadow holes last until the Nanite geometry finishes streaming; setting `r.RayTracing.Nanite.Mode 0` fixed them there. Relevant to a cold start (the first seconds after a map load). Test: record the first 20 s of a first launch with `-clearPSODriverCache` and compare with the second run.
8. PSO precaching delays the render proxy. CORRECTION to pass 1: in UE 5.9 `r.PSOPrecache.ProxyCreationWhenPSOReady` and `r.PSOPrecache.ProxyCreationDelayStrategy` are deprecated (PSOPrecache.cpp:43-60 logs a warning and translates them), and `r.PSOPrecaching.WaitForHighPriorityRequestsOnly` is replaced by `r.PSOPrecaching.MinPriorityForActivePrecacheRequests` (0 all, 1 medium and above, 2 high and above, 3 highest only; PipelineStateCache.cpp:222-231). The live variable is `r.PSOPrecache.ProxyCreationStrategy`, read-only, default 1 = "Delay proxy creation when PSOs are still compiling"; 0 = always create; 2 = use fallback material (PSOPrecache.cpp:34-41). With default 1 a component's proxy does not exist until its PSOs compile, so objects are literally absent for the first seconds of a first launch, longer when 75% of the CPU threads are busy compiling and for materials with many permutations (Substrate and ray tracing shaders). The project's own comment (DefaultEngine.ini:13-14) records that hit lighting made the first 40 seconds of a first launch run at 8 fps because a shader per material was prepared. Test: set `[ConsoleVariables] r.PSOPrecache.ProxyCreationStrategy=2` (or 0) in DefaultEngine.ini and compare the first 40 s of a first launch (`-clearPSODriverCache`, `Saved\Config` cleared); confirm whether things are present from frame one. Cost: one package.
9. Lumen far field: `r.LumenScene.FarField` default 0 in source; the Lumen doc says far-field traces need HLOD1 built and the culling radius to match `r.LumenScene.FarField.MaxTraceDistance` (default 10 km). Not enabled in this project.
10. Lumen scene coverage: a mesh with no distance field or surface-cache card contributes nothing to GI or reflections. The project keeps distance fields (`r.GenerateMeshDistanceFields=True`; `r.DistanceFields.SupportEvenIfHardwareRayTracingSupported` default 1, ReadOnly, DistanceFieldAtlas.cpp). `r.MeshCardRepresentation.SkeletalMesh` is on by default per the Lumen doc. Test: `r.Lumen.Visualize.CardPlacement 1` in a Test build.
11. Hit lighting: `r.Lumen.HardwareRayTracing.LightingMode` default 0 (surface cache lighting); the project's settings page sets it to 2 when "Rays" is above 1 (`ACSettings.cpp:701-702`). `BaseScalability.ini` allows hit lighting only at GI level 3 (`r.Lumen.HardwareRayTracing.HitLighting.Allowed=1`, line 467). Hit lighting costs a shader per material on first use, which is the 40-second first launch the comment records.
12. Translucent objects and decals: `r.RayTracing.ExcludeTranslucent` default 0; `r.RayTracing.ExcludeDecals` default 0 (RayTracing.cpp). If translucent things vanish only with RT on, culling (item 1) is the documented cause.
13. World-position-offset: the engine has `r.RayTracing.Geometry.StaticMeshes.WPO`, `.WPO.Culling` and `.WPO.CullingRadius`, and a 5.7 crash log states Nanite instanced meshes with WPO are not supported in ray tracing yet — [Epic forum](https://forums.unrealengine.com/t/unreal-5-7-raytracing-crash/2680260) (search summary). Test: list props with WPO materials.
14. Skeletal Nanite vegetation missing from the RT scene (UE 5.7): [Epic forum](https://forums.unrealengine.com/t/nanite-vegetation-with-skeletal-meshes-not-visible-in-rt-scene/2734586) (search summary; foliage only).
15. UE 5.7.4 GPU page fault or device hung in Lumen hardware ray tracing and virtual shadow maps when skeletal-mesh actors spawn and despawn quickly: the reporter's workaround was turning off "Visible in Raytracing" on those meshes and "Affect Ray Tracing Reflections/GI" on attached lights; Epic (July 2026) said it is not a known issue, may be a resource-lifetime problem or the driver running out of shader heap while compiling RT shaders, asked for an Aftermath dump, and suggested `r.RayTracing.UseReferenceBasedResidency=0` — [Epic forum](https://forums.unrealengine.com/t/gpu-crash-pagefault-mmu-fault-in-lumen-hwrt-and-vsm-on-dynamic-skeletal-mesh-despawn-world-streaming/2743689) (fetched). Relevant because the game spawns and destroys fighters, crowds and effects. A safe A/B: a packaged run with `r.RayTracing.Geometry.SkeletalMeshes=2`.
16. Skinned meshes add per-frame acceleration-structure update cost proportional to skinned triangles (Lumen doc). `r.RayTracing.DynamicGeometry.MaxUpdatePrimitivesPerFrame` is 1000 at GI level 1 and -1 (unlimited) at levels 2 and 3 (BaseScalability.ini lines 374, 422, 471); a limit means some dynamic geometry updates wait.
17. VRAM exhaustion can give missing geometry or a device-removed: "Out of video memory" crashes were reported on 5.6 to 5.8 with Nanite, Lumen and VSM, in one report with VRAM free — [UE 5.8 thread](https://forums.unrealengine.com/t/d3d12-5-8-out-of-video-memory-crash-with-vram-and-ram-free/2731382), [5.6.0 thread](https://forums.unrealengine.com/t/a-lot-of-out-of-video-memory-crashes-on-5-6-0/2651528). Test: Task Manager GPU memory during the longest beat on the 4060 laptop (8 GB).
18. A/B method in a package: `r.Lumen.HardwareRayTracing 0` (software Lumen) and `r.RayTracing.Culling 0` are the two switches; `r.RayTracing` itself is project-level and read-only. In Shipping `-ExecCmds` is compiled out (Exec.h:12-14: UE_ALLOW_EXEC_COMMANDS follows UE_ALLOW_EXEC_COMMANDS_IN_SHIPPING), so run the A/B in a Test or Development package, or by ini.

### Inferences
- Likeliest causes for the human's unreproducible disappearance, in order: (a) proxy creation delayed by PSO precaching on a cold start (item 8, a documented design and the 5.9 default); (b) RT culling mode 3 plus reference-based residency dropping small or far objects from reflections (items 1-2); (c) the first-launch benchmark choosing a GI quality that removes skeletal meshes from the RT scene (item 4); (d) Nanite fallback and streaming (items 6-7).
- Items 1, 2 and 8 can be A/B tested by three ini lines in one package; item 4 by one log line.

### Gaps
- No Epic page lists "things vanish" causes in one place; the list is assembled from engine source defaults plus forum reports. A reported 5.7 packaged-build vanishing thread (Nanite plus Lumen hardware reflections) had no answer in the search results. Nothing here was tested in a package by me (read-only).


## P2-C. Start-up settings (verified in the UE 5.9 engine source on disk)

### Takeaway
The engine already chooses safe defaults (borderless at desktop size, resolution clamped to the desktop, discrete GPU preferred, VSync interval 1, uncapped frame rate, HDR off). The risks are the paths that skip the project's deferral fix (Alt+Enter, F11), command-line switches that are compiled out of Shipping, and laptops where the integrated GPU wakes at start-up.

### Cited Findings (engine source, UE 5.9.0)
- Default window mode is `WindowedFullscreen` ("should be the general default for games") and the default resolution is (0,0), which makes the engine fall back to the desktop size — `Engine/Source/Runtime/Engine/Private/GameUserSettings.cpp` `GetDefaultWindowMode`, `GetDefaultResolution` (lines ~821-834). The project's settings page defaults `window` to index 1 = Borderless (`ACSettings.cpp:228`).
- A resolution larger than the desktop is clamped to the desktop unless `-ForceRes`; in windowed mode the engine picks the largest "convenient" windowed size with the monitor's aspect; UE 5.9 stops clamping `-ResX/-ResY` under `-RenderOffScreen` (comment in `GameEngine.cpp` ~410-420). Switches honoured in Shipping (not inside a `!UE_BUILD_SHIPPING` block): `-Windowed`, `-FullScreen` (exclusive if `r.FullScreenMode` is 0, otherwise borderless), `-ResX=`, `-ResY=`, `-Res=WxH[w|f|wf]`, `-WinX=`, `-WinY=`, `-ForceRes`, `-Portrait` (`GameEngine.cpp:286-330, 414, 570`).
- Compiled out of Shipping: `-ExecCmds=`, `-vsync`, `-novsync` live in a `#if !(UE_BUILD_SHIPPING) || ENABLE_PGO_PROFILE` block (`UnrealEngine.cpp` ~2548-2562). Set VSync and caps through `UGameUserSettings` or ini, not the command line, for a Shipping test. The project already reads its own switches with `FParse` (`-ACQuality=`, `-ACDLSS=`), which work in Shipping.
- VSync and frame cap: `rhi.SyncInterval` default 1 (`RHIUtilities.cpp`), `r.VSync` mirrored by `UGameUserSettings::SetVSyncEnabled`, `t.MaxFPS` default 0 = uncapped (`UnrealEngine.cpp`), `UGameUserSettings::SetFrameRateLimit` calls `GEngine->SetMaxFPS` (`GameUserSettings.cpp:415`). The swapchain sync mode falls back to RHI-thread sync when VSync is off (`FrameEndSync.cpp`).
- Fullscreen toggle: `UGameViewportClient` (Alt+Enter, F11) picks `Fullscreen` only if `r.FullScreenMode == 0` and exclusive fullscreen is supported, else `WindowedFullscreen` (`GameViewportClient.cpp`, search `r.FullScreenMode`). `UGameUserSettings::SetPreferredFullscreenMode` writes `r.FullScreenMode` (`GameUserSettings.cpp:432-436`).
- Multiple monitors: `UGameUserSettings` stores `DisplayID` and `DisplayIndex`; `ApplyResolutionSettings` resolves the monitor with `GetClosestMonitorFromIDAndIndex` and calls `RequestResolutionChange(..., MonitorIndex)` (`GameUserSettings.cpp:~815`).
- HDR: `r.HDR.EnableHDROutput` default 0 (`RenderCore.cpp`); `UGameUserSettings::EnableHDRDisplayOutput` refuses if `SupportsHDRDisplayOutput()` or `IsHDRAllowed()` is false (`GameUserSettings.cpp:~807`). The project changes HDR only on request (`ACSettings.cpp:~765`), a fix for the Nov 13 crash.
- Hybrid graphics: the Windows launcher exports `NvOptimusEnablement = 1` and `AmdPowerXpressRequestHighPerformance = 1` (`Launch/Private/Windows/LaunchWindows.cpp:45-49`). Adapter choice (`WindowsD3D.cpp`): WARP skipped unless `-AllowSoftwareRendering` or `-warp`; integrated (UMA) adapters are not preferred; the adapter with the most `DedicatedVideoMemory` wins; switches `-preferNvidia`, `-preferAMD`, `-preferIntel`, `-preferMS`; cvar `r.GraphicsAdapter` (explicit index). New in 5.9: `r.D3D12.ProbeCandidateAdaptersOnly` (default 0, ReadOnly; also `-D3D12ProbeCandidateAdaptersOnly`) avoids creating test devices on every adapter; its help says an idle integrated GPU powers down after about 50 ms and a call during the power cycle waits about 0.5 s on the game thread before the project module starts. Candidate: set `[ConsoleVariables] r.D3D12.ProbeCandidateAdaptersOnly=1` (the code reads that ini section itself because the probe runs before cvars load). Cost 10 min plus one laptop start-up timing; untested.
- Auto-detect: `RunHardwareBenchmark` then `ApplyHardwareBenchmarkResults` set each quality group from a CPU index and a GPU index using `BaseScalability.ini` `[ScalabilitySettings]` `PerfIndexThresholds_*` = "GPU 18 42 115" for resolution, AA, GI, reflections, post, textures, foliage, shading, and "Min 18 42 105" (slower of CPU and GPU) for view distance, shadows, effects; `PerfIndexValues_ResolutionQuality="50 71 87 100 100"`. The console command `scalability auto` prints the indices (`BaseScalability.ini` lines 16-38). Index below 18 gives level 0, 18-42 level 1, 42-115 level 2, 115 and above level 3.
- Focus loss: `UEngine::bPauseOnLossOfFocus` default false (`BaseEngine.ini:334`, `Engine.h:1847`); `[/Script/Engine.InputSettings] bShouldFlushPressedKeysOnViewportFocusLost` is True in this project (DefaultInput.ini:73); `[Audio] UnfocusedVolumeMultiplier` controls background volume (project sets 1.0). `bThrottleCPUWhenNotForeground` is an editor setting only.
- Audio device change: the Windows audio stack has an `IMMNotificationClient` (`AudioDeviceEnumeration/Windows/WindowsMMDeviceEnumeration/Private/WindowsMMNotificationClient.cpp`) and the mixer can swap output (`AudioMixerBlueprintLibrary.cpp:1044 SwapAudioOutputDevice`). Behaviour on a default-device change during play was not tested.

### Inferences
- Because `-vsync` and `-ExecCmds` are dead in Shipping, the project's VSync-on-first-launch logic (`ACGameMode.cpp:51-52`) is the right approach; verify with `rhi.SyncInterval` in a Test build.
- A judge's ultrawide monitor needs the HUD and cuts to be tested at 21:9 and 32:9; the engine's behaviour is only the window size; aspect handling is project code and was not examined.

### Gaps
- DPI scaling for the Canvas-drawn HUD, multi-monitor window placement when the monitor was removed since the last run, and the effect of Windows scaling above 100% on `-ResX`: not verified in source in this pass.

## P2-D. Texture streaming, VRAM budgets on 8 GB, async loading and preloading

### Cited Findings (engine files, UE 5.9.0)
- `[TextureStreaming] PoolSizeVRAMPercentage=70` in `Engine/Config/BaseGameUserSettings.ini`; `r.Streaming.PoolSize` default -1 (= "default pool size") but `BaseScalability.ini` sets it per `TextureQuality` level: 400 (0), 600 (1), 800 (2), 1000 (3), with `r.Streaming.LimitPoolSizeToVRAM` 1, 1, 1, 0, `r.Streaming.MipBias` 16, 1, 0, 0 and `r.MaxAnisotropy` 1, 2, 4, 8 (`BaseScalability.ini` `[TextureQuality@N]`, lines ~170-230 of that section).
- Pool logic (`Engine/Private/Streaming/AsyncTextureStreaming.cpp:662-676`): when the percentage is above 0 the usable VRAM is `max(TotalVRAM * 70%, TotalVRAM - r.Streaming.PoolSize.VRAMPercentageClamp MB)`; the budget available for streaming is that minus the memory used by non-streaming resources, capped at the pool size, and it replaces the pool if `LimitPoolSizeToVRAM` is set or if it is larger. `r.Streaming.PoolSize.VRAMPercentageClamp` default 1024 MB, flagged `ECVF_Cheat` (`TextureStreamingHelpers.cpp`).
- Other defaults: `r.Streaming.FullyLoadUsedTextures` 0, `r.Streaming.UseAllMips` 0, `r.Streaming.FramesForFullUpdate` 5, `r.Streaming.PoolSizeForVirtualTextures` 0 (GPU-feedback driven), `r.VT.PoolSizeScale` 1.0 (`TextureStreamingHelpers.cpp`, `VirtualTexturePoolConfig.cpp`).
- Warm a texture before a beat: `UStreamableRenderAsset::SetForceMipLevelsToBeResident(float Seconds, int32 CinematicLODGroupMask = 0)` (`Engine/Classes/Engine/StreamableRenderAsset.h:181`).
- Async loading: `FStreamableManager::RequestAsyncLoad(...)` (`Engine/Classes/Engine/StreamableManager.h:758, 774`); `s.AsyncLoadingTimeLimit` (ms per frame spent on async loading), `s.UseBackgroundLevelStreaming` (0 blocks the game thread during level loads), `s.PriorityAsyncLoadingExtraTime`, `s.LevelStreamingActorsUpdateTimeLimit` (CoreSettings.cpp, AsyncLoading.cpp); `s.AsyncLoadingThreadEnabled` is "a placeholder ... not used in runtime".
- Lumen and VSM memory levers from the scalability tables (`BaseScalability.ini`): `r.LumenScene.SurfaceCache.AtlasSize` 2048 (GI 1), 3584 (GI 2), 4096 (GI 3); `r.Shadow.Virtual.MaxPhysicalPages` 512 (shadow 0-1), 2048 (2), 4096 (3); VSM pool overflow causes corruption, check `r.Shadow.Virtual.Stats` — [Epic VSM doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine). `r.DistanceFields.SupportEvenIfHardwareRayTracingSupported=0` saves memory and update cost when hardware RT is available but disables the runtime HWRT toggle and the software fallback — [Epic Lumen doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine); do not set it here (the project needs the software fallback).
- Ray-tracing memory: `r.RayTracing.Nanite.MaxStagingBufferSizeMB` default 1024 and `r.RayTracing.Nanite.BLAS.Cache.Size` exist (cvar list in `NaniteRayTracing.cpp`); with `r.RayTracing.Nanite.Mode=0` (fallback mesh) neither is in play.

### Inferences
- On a 4060 laptop (8 GB), 70% of VRAM is about 5.6 GB for streaming textures plus non-streaming render targets; Lumen surface cache, VSM pool, RT acceleration structures, DLSS and the framebuffer share the rest. If Task Manager shows near-full dedicated GPU memory in the longest beat, the cheap steps are: `[TextureStreaming] PoolSizeVRAMPercentage=60` (estimate; no source for the best value), `r.Streaming.MipBias=1`, `r.Shadow.Virtual.MaxPhysicalPages=2048`. Measure, do not guess.
- Preload before a beat, not at it: a hidden texture warm-up with `SetForceMipLevelsToBeResident(10.0)` on the next room's hero materials during the loading card is a few lines of code; test on a cold start.

### Gaps
- No Epic-published per-frame cost numbers for Lumen, VSM, volumetric fog, Niagara or translucency in this engine; costs must be measured with `ProfileGPU` or `stat gpu` in a Test build. VSM page counts and scalability tables above are the exact levers.

## P2-E. CPU-side crash causes and how to find each (project-specific where verified)

### Cited Findings
- GC cadence in the package: `gc.TimeBetweenPurgingPendingKillObjects=61.1` (BaseEngine.ini:1750; code default 60), `gc.AllowParallelGC=True`, `gc.IncrementalBeginDestroyEnabled=True` (granularity 10), `gc.CreateGCClusters=True`, `gc.MinGCClusterSize=5`, `gc.ActorClusteringEnabled=False`, `gc.AssetClustreringEnabled=False` (sic), `gc.MaxObjectsNotConsideredByGC=1`, `gc.NumRetriesBeforeForcingGC=10` (BaseEngine.ini:1745-1757). `gc.MaxTimeForFinishDestroyGC=10` s; `gc.FlushStreamingOnGC` default 0; `gc.MaxObjectsInGame` override 0 (`GarbageCollection.cpp`, `UObjectBase.cpp`). Forced collection: `UEngine::ForceGarbageCollection(bool bFullPurge = false)` (`Engine/Classes/Engine/Engine.h:2817`).
- GC verification: `gc.VerifyAssumptions` default `!UE_BUILD_SHIPPING && !UE_BUILD_TEST && !WITH_EDITOR` (so on in a Development package, off in Test and Shipping); command line `-VERIFYGC` / `-NOVERIFYGC` (`Obj.cpp`); `gc.VerifyObjectsDestroyed` default `UE_BUILD_DEBUG`; `gc.VerifyUObjectsAreNotFGCObjects` default 1; `gc.GarbageEliminationEnabled`; `gc.PendingKillEnabled` exists (`GarbageCollection*.cpp`, `UObjectGlobals.cpp`).
- Allocator switches exist only outside Shipping: `-ansimalloc`, `-mimalloc`, `-binnedmalloc`, `-binnedmalloc2`, `-binnedmalloc3`, `-stompmalloc`, and `-stomp2malloc` when `WITH_MALLOC_STOMP2` (`Core/Private/Windows/WindowsPlatformMemory.cpp:173-229`, whole block under `#if !UE_BUILD_SHIPPING`). So a stomp-allocator run needs a Development (or Test) package. The stomp allocator is not in Shipping.
- Sanitizers: no address-sanitizer switch found in the Windows target rules on disk (the only matches are in the Android toolchain); not available as a quick option here.
- Shipping compiles out `check`, `ensure` and logging: `DO_CHECK` and `DO_ENSURE` equal `USE_CHECKS_IN_SHIPPING` (0) and `NO_LOGGING = !USE_LOGGING_IN_SHIPPING` in Shipping; Test has `NO_LOGGING 0`, `ALLOW_CONSOLE 1` and the same check macros; Development has `DO_CHECK 1`, `DO_ENSURE 1` (`Engine/Source/Runtime/Core/Public/Misc/Build.h:201-350`). Cheat cvars are disabled in Shipping and in Test unless `ALLOW_CHEAT_CVARS_IN_TEST` (`Build.h:440`). Hang and hitch detectors are on in non-Debug game builds (`Build.h:447, 460`).
- Logging in Shipping: `bUseLoggingInShipping`, `bUseConsoleInShipping`, `bUseChecksInShipping`, `bLoggingToMemoryEnabled`, `bAllowProfileGPUInShipping`, `bAllowProfileGPUInTest` are `TargetRules` properties, each `[RequiresUniqueBuildEnvironment]` (`Engine/Source/Programs/UnrealBuildTool/Configuration/Rules/TargetRules.cs:1709-1744`). On an installed engine a target that changes them must set `bOverrideBuildEnvironment = true`, which recompiles engine modules for the project (hours; engine source is present on disk; not tried). The cheaper route: a Test configuration package gets logs and console with no target change.
- Crash capture on Windows: `Saved/Crashes/<GUID>/` gets `CrashContext.runtime-xml` and `UEMinidump.dmp` in-process (`WindowsPlatformCrashContext.cpp:416-419, 1031`); minidump type is Normal plus thread info and indirectly referenced memory for non-continuable crashes, controlled by `WindowsPlatformCrashContext.MinidumpIncludeReferencedMemory` (default true, line 124-129); `-fullcrashdump` writes full memory dumps (`GenericPlatformCrashContext.cpp:477-479`); `-nocrashreports` is honoured (`AssertionMacros.cpp:606, 665`); `[CrashReportClient] CrashHandlingTimeoutSecs` (line 198). The Crash Report Client is not staged because `IncludeCrashReporter=False` (BaseGame.ini:110), and the project does not set it, so no upload and no dialog is expected; the folder is local only.
- Symbols: `-nodebuginfo` leaves no PDB in the package (`tools/package.ps1:78`); crash addresses are `module+offset` and resolve only against the PDB of that exact build (`tools/symbolize.py` reads `AsCharged/Binaries/Win64`).
- Common causes in this project's code, each found by grep: static raw `UObject` pointers (P2-A risky item 11); a constructor `LoadObject` (item 12); timers use `CreateWeakLambda` (good, `ACCombatSubsystem.cpp:295`, `ACEnemy.cpp:875`, `ACHUD.cpp:1231`, `ACPlayer.cpp:1193`, `ACSoundBank.cpp:365`); one core ticker lambda captures nothing (`ACSettings.cpp:739`); `ACLaunch.cpp:171` `AddToRoot()` a world and says the engine removes the root (a leak or a double-root hazard if the map is reloaded; verify). Header fields: the project's UPROPERTY use is high (ACFighter.h 17, ACPlayer.h 14, ACEnemy.h 12 ...); `ACCrowd.h`, `ACMenuSurface.h`, `ACSettings.h`, `ACTuning.h`, `ACPoses.h` have none (they hold plain data or no UObject pointers; not audited line by line).
- How to find each class: dangling UObject pointer after GC — package a Development build and run with `-VERIFYGC` and `gc.TimeBetweenPurgingPendingKillObjects 5` (the latter is a runtime cvar, so use the console or an ini) so GC runs often; timers and delegates outliving objects — use weak lambdas or `TWeakObjectPtr`; teardown order — run the end card and quit three times with `-stompmalloc` in Development; constructor loading — grep `LoadObject` in `AACxxx::AACxxx`.

### Inferences
- Setting `gc.TimeBetweenPurgingPendingKillObjects=5` in a Development package is a cheap stress test of every raw pointer in the code; the opposite setting (a large value, or a forced GC at the loading card) is the shipping mitigation, because `ForceGarbageCollection` at a beat boundary hides the 61 s GC from play. The risk of a large interval is memory growth over a 5-10 minute film; measure.

### Gaps
- GPU-crash and device-removed handling is in pass 1 (Epic's GPU-crash page). No source found for a watchdog or safe-mode pattern in engine code; that remains a design suggestion.

## P2-F. Profiling in a Test or Shipping build

### Cited Findings
- Build.h: CPU profiler trace macros are compiled out of Shipping (`CpuProfilerTrace.h:20`: `#if UE_TRACE_ENABLED && !UE_BUILD_SHIPPING`; same for `CsvProfilerTrace.h:13`, `CountersTrace.h:17`, `CallstackTrace.h:14`). So Unreal Insights timing is useful in Development and Test packages, mostly empty in Shipping. `UE_TRACE_ENABLED` is set by the target (`UEBuildTarget.cs:6836-6841`).
- `WITH_PROFILEGPU` is true outside Shipping and Test, in Test when `ALLOW_PROFILEGPU_IN_TEST`, in Shipping when `ALLOW_PROFILEGPU_IN_SHIPPING` (`Build.h:411`); same pattern for `WITH_DUMPGPU` (`Build.h:422`) and `WITH_GPUDEBUGCRASH` (`Build.h:433`). Without those target flags, `ProfileGPU` is unavailable in a Test package; Development has it.
- Trace switches: `-trace=cpu,frame,bookmark` (example from Epic), `-tracehost=<ip>`, `-tracefile` or `-tracefile=<name>`, `-statnamedevents`, `-tracetailmb=N` (default 4), `-notraceserver`, `-trace=memalloc,callstack,memtag` for memory; Insights saves `.utrace` and `.ucache`; trace server `UnrealTraceServer.exe` listens on port 1981 — [Epic Insights reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-reference-in-unreal-engine-5), [Epic Insights doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine). The page says nothing about Test or Shipping.
- PSO timers in Insights ("PSOPrecache: Missed", "Too Late") and `stat PSOPrecache`, validation levels: pass 1.
- VSM profiling: `r.Shadow.Virtual.Stats 1` (or `basic`), `trace.enable counters,vsm`, `r.RDG.AsyncCompute 0` for accurate GPU timing (profiling only); visualisation modes work outside Shipping only — [Epic VSM doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine).
- Lumen: `r.Lumen.Visualize.CardPlacement 1`, `r.DistanceFields.LogAtlasStats 1`; Lumen scalability targets about 8 ms at Epic and 60 fps at High, per Epic's doc (console-class, 1080p internal); hardware RT has high scene-setup cost in large scenes and per-frame cost for skinned meshes — [Epic Lumen doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine).
- The project already measures PSO creation and hitches at run end (`ACGameMode.cpp` EndPlay, `PipelineStateCache::GetPSORuntimeCreationStats`), and records frame times with a self-play file (`ACDirector.cpp:1474-1512`).

### Gaps
- Exact `stat` command list for a Test build was not verified in source (the stat system is gated by `STATS` in `Build.h`; the bundled docs pages did not list them). Common ones to try: `stat unit`, `stat unitgraph`, `stat gpu`, `stat rhi`, `stat streaming`, `stat psoprecache` (the last is documented by Epic).

## P2-G. Input in a package

### Cited Findings
- Enhanced Input C++ (Epic): `UInputAction`, `UInputMappingContext`, `UEnhancedInputLocalPlayerSubsystem::AddMappingContext(Context, Priority)`, `UEnhancedInputComponent::BindAction(Action, ETriggerEvent::Triggered, ...)`, value read with `FInputActionValue::Get<T>()`; `UEnhancedPlayerInput::InjectInputForAction` for simulated input; debug with `showdebug devices` — [Epic Enhanced Input doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine). The project sets Enhanced Input as the default classes (DefaultInput.ini:86-87) and has `Scripts/make_input_actions.py`.
- Keyboard-and-pad together: both device types feed the same player input; to follow the device in prompts, bind to `UInputDeviceSubsystem::OnInputHardwareDeviceChanged` (and its native variant `OnInputHardwareDeviceChangedNative`) and read `GetMostRecentlyUsedHardwareDevice(FPlatformUserId)`; the hardware record is `FHardwareDeviceIdentifier` with `EHardwareDevicePrimaryType` = Unspecified, KeyboardAndMouse, Gamepad, Touch, MotionTracking, RacingWheel, FlightStick, Camera, Instrument, ... (`Engine/Classes/GameFramework/InputDeviceSubsystem.h:196, 210, 219-222`; `InputSettings.h:442-452`).
- Remote Desktop: on Windows the engine simulates raw mouse input for remote sessions only in non-Shipping builds. `static int32 EnableRawInputSimulationOverRDP = true;` and `ForceRawInputSimulation` (cvars `Slate.EnableRawInputSimulationOverRDP`, `Slate.ForceRawInputSimulation`) are inside `#if !UE_BUILD_SHIPPING`; the `#else` branch sets `EnableRawInputSimulationOverRDP = false` (`ApplicationCore/Private/Windows/WindowsApplication.cpp:832-848, 1195 ShouldSimulateRawInput`). So a Shipping game run over Remote Desktop gets no simulated raw input; high-precision mouse look can misbehave there (RDP delivers absolute coordinates). Cheap mitigation: a fallback look mode that uses cursor deltas when `FPlatformMisc::IsRemoteSession()` is true (that function is what the engine calls). Not tested.
- Other raw-input cvars: `WindowsApplication.UseRawInputKeyboardDuringHighPrecisionMouse`, `WindowsApplication.UseWorkerThreadForRawInput` (both default off, `WindowsApplication.cpp:855-935`).
- Focus: `bShouldFlushPressedKeysOnViewportFocusLost` (project True) avoids stuck keys; `DefaultViewportMouseCaptureMode` and `bCaptureMouseOnLaunch` (DefaultInput.ini:69, 81) control capture at start.

### Gaps
- Key-prompt icon APIs (CommonUI input data, `UCommonInputSubsystem`) were not read; the device-change events above are the engine-level hook.

## P2-H. Save data and config isolation

### Cited Findings
- `-UserDir=<path>` overrides the user directory: relative paths are resolved against the project directory, absolute paths are used as given; `FPaths::ProjectUserDir()` returns it first, then the default `%LOCALAPPDATA%\<ProjectName>\` (installed or packaged games), else the project folder (`Core/Private/Misc/Paths.cpp:469-495, 1998-2020`; the `ShouldSaveToUserDir` test includes a custom user dir, line 191). `ProjectLogDir` and `ProjectSavedDir/Crashes` follow `ProjectSavedDir`.
- The project stores settings and progress through `GGameUserSettingsIni` (`ACSettings.cpp:473-518`, `ACDirector.cpp:1164-1180`, key "Furthest"), which lives in `Saved\Config\Windows\GameUserSettings.ini`, plus `Saved\PlayNotes`, `Saved\Screenshots`, `Saved\selfplay_frames.txt`, `Saved\Logs`, `Saved\Crashes` (`ACLaunch.cpp:113`, `ACPlayerController.cpp:449`, `ACDirector.cpp:1512`). Lane and driver packages share one `Saved` (recorded in the project's notes); `-UserDir=<folder>` per run gives each its own.
- What a clean test must remove or set aside: `%LOCALAPPDATA%\AsCharged\Saved` (at least `Saved\Config`, so the benchmark and first-launch path run, as `selfplay.ps1:35` does); the GPU driver's shader cache is cleared per run with `-clearPSODriverCache` (Epic PSO doc, pass 1). A truly cold test also needs a machine or account that never ran the game.

### Gaps
- The engine's own shader pipeline cache user file location and whether a half-written cache can crash start-up in 5.9 (a startup crash on a half-written PSO cache is reported for one third-party game; [geekpage article](https://thegeekpage.com/fix-dawnwalker-ue5-pso-cache-crash-on-startup/), search result only).

## P2-I. DirectX 11 fallback and the hardware ray-tracing check, with a safe degrade path

### Cited Findings
- RHI selection (`Engine/Source/Runtime/RHI/Private/Windows/WindowsDynamicRHI.cpp`): search order D3D12 then D3D11 (`GRHISearchOrder`, lines 117-118); `DefaultGraphicsRHI` from the project settings is the primary choice; the game can read a user preference from `GameUserSettings.ini` `[D3DRHIPreference] PreferredRHI=dx12|dx11|vulkan|opengl` and `PreferredFeatureLevel=sm5` (lines ~1000-1060), gated by `[RHI] bUsePreferredRHI` and `[RHI] bBlockSM5` in the engine ini; a GPU can be put on `DeviceAvoidRHIList` for `D3D11_SM5`.
- Fallback: if the chosen RHI and feature level is not supported and was not forced, the engine logs "RHI ... is not supported on your system, attempting to fall back to RHI ..." and tries the next; if none works it logs "No RHI was supported, failing initialization" (`WindowsDynamicRHI.cpp` ~1400-1426). If the command line forces `-d3d12`, `-d3d11`, `-sm5` or `-sm6`, an unsupported RHI makes the game refuse to start (comment above the loop, line ~1344). `-d3d12`, `-d3d11`, `-vulkan`, `-opengl` are mutually exclusive (line 1111).
- Ray-tracing checks (`RenderCore/Public/RenderUtils.h:636-669`, `RenderUtils.cpp:1956-2005`): `IsRayTracingEnabledForProject(EShaderPlatform)` needs RHI support plus inline ray tracing support plus the project platform mask; `IsRayTracingAllowed()` asserts `GIsRHIInitialized` (callable only after the RHI is up); `IsRayTracingEnabled()` = `IsRayTracingAllowed() && r.Raytracing.Enable != 0`. The project already uses `IsRayTracingEnabled()` to grey out ray options (`ACSettings.cpp:183, 189, 699`), which is the exact API for the check.
- Lumen's own fallback: `r.Lumen.HardwareRayTracing` (default 1) "Uses Hardware Ray Tracing for Lumen features, when available. Lumen will fall back to Software Ray Tracing otherwise" (`LumenHardwareRayTracingCommon.cpp`). Software Lumen needs DX12 SM6 and `r.GenerateMeshDistanceFields` — [Epic Lumen doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine); the project has distance fields on and `r.Lumen.TraceMeshSDFs=0`.
- Substrate on D3D11/SM5 uses one closure per pixel (`BaseWindowsEngine.ini` `[ShaderPlatformConfig PCD3D_SM5] SubstrateMaxClosuresPerPixel=1`), so a DX11 run also changes materials.

### Inferences
- The safe degrade path already exists in code: no RT GPU gives `IsRayTracingEnabled()` false, rays options are blocked, Lumen falls back to software. What is untested is (a) a GPU without SM6 or DX12 (D3D11 path, different look; consider a plain, clearly labelled "compatibility" message instead), and (b) an RT-capable GPU whose driver is old. A cheap test: launch with `-d3d11` and with `-sm5` on the 4060 laptop and look at the log lines named above plus a screenshot.
- Never ship a forced `-d3d12` shortcut: it disables the fallback.

### Gaps
- No source on how many judge PCs lack DX12 or hardware RT; likely few (Epic's Lumen doc names RTX 2000 or RX 6000 and newer for hardware RT).

## P2-J. Size trimming, compression and package options

### Cited Findings
- Defaults inherited from `Engine/Config/BaseGame.ini:94-104`: IoStore on, Zen store on, compressed, Oodle Kraken, effort level 4 for Test and Shipping, 7 for Distribution, `PackageCompressionMinBytesSaved=1024`; block size default 64 KB (option `-compressionblocksize=` via `PackageAdditionalCompressionOptions`). `ProjectPackagingSettings.h` documents effort level as encode-time only ("does not affect decode speed", lines 352-362).
- Oodle Texture: `BaseEngine.ini:3729-3748`: `TextureCompressionFormat="TextureFormatOodle"`, `[TextureFormatOodleSettings] bFinalUsesRDO=false FinalRDOLambda=30`. Turning `bFinalUsesRDO=true` in `DefaultEngine.ini` shrinks cooked textures at some quality cost; the package is at 693 MB against the 1 GB limit, so this is not needed now. It is a lever if the limit is approached.
- Packaging options available (`ProjectPackagingSettings.h`): `bSkipEditorContent` ("Exclude editor content when cooking", can break content that uses it), `bSkipMovies`, `CulturesToStage`, `IncludeDebugFiles`, `bGenerateChunks`, `bShareMaterialShaderCode`, `IncludeCrashReporter`, `UsePakFile`, `bUseIoStore`, `bUseZenStore`, `bMakeBinaryConfig`.
- Where the 693 MB goes (files on disk): `AsCharged-Windows.ucas` 520 MB, exe 175 MB, `nvngx_dlss.dll` 58.8 MB, `nvngx_dlssd.dll` 28.6 MB (Ray Reconstruction, likely unused), `DirectML.dll` 18.5 MB, `onnxruntime.dll` 17.3 MB (from the engine NNE plugin, staged under `Engine/Plugins/NNE/NNERuntimeORT`), `vc_redist.x64.exe` 18.6 MB, `vc_redist.arm64.exe` 11.8 MB, `GFSDK_Aftermath_Lib.x64.dll` 5.8 MB, `D3D12Core.dll` 5.0 MB, `d3d12SDKLayers.dll` 5.0 MB. The audio default format is Bink Audio (`BaseGameUserSettings.ini` `[Audio] PlatformFormat=BINKA`).
- Zen: the package log shows "zenstreaming=0" (the build did not stream from Zen), and Bink or movie files in this project are not used (no `MediaPlayer` in `AsCharged/Source` or `Scripts`; verify the film clips are not played from files).

### Inferences
- Safe, cheap trims: drop `vc_redist.arm64.exe` (needs an engine-side edit or a post-step delete before zipping; 11.8 MB), `d3d12SDKLayers.dll` (5 MB, debug layer; confirm nothing loads it), and possibly `nvngx_dlssd.dll` (28.6 MB) if Ray Reconstruction is unused; each carries a small risk of a start-up failure, so only with a clean-folder run after the change. None is needed for the 1 GB limit.

### Gaps
- Not verified: a project-level key to exclude `NNERuntimeORT`, per-texture-group size levers, audio quality settings, and a cook-rules audit of what else is in the 520 MB container (a `UnrealPak`-style listing was not run; the instructions forbid running tools).

## P2-K. Gauntlet, unattended runs, and the antivirus, SmartScreen, long path and zip checks

### Cited Findings
- Gauntlet (Epic): `RunUAT.bat RunUnreal -test=UE.TargetAutomation -runtest=<name> -project=<uproject> -build=<packaged folder>` runs automation on a packaged client; `UE.BootTest` "starts the project Client and exits after initialization" and fails on crashes, asserts, fatal errors; `-ResumeOnCriticalFailure` caps at three attempts; exit codes and result-file locations are not documented there — [Epic Gauntlet doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/running-gauntlet-tests-in-unreal-engine). The project's `selfplay.ps1` and `smoke.ps1` already cover crash detection (`Saved\Crashes` newer than launch) and frame capture; Gauntlet would add machinery the project rules ask to avoid.
- Automation tests are compiled out of Shipping (`WITH_AUTOMATION_WORKER !UE_BUILD_SHIPPING`, `Build.h:127`), so Gauntlet `UE.TargetAutomation` needs a Development or Test package.
- SmartScreen: checks downloaded files against a list of malicious items and against well-known, frequently downloaded files; a file not on that list triggers a warning "advising caution"; apps, files and certificates with no reputation present a warning, those with established reputation do not; it checks files that browsers and email clients download and run; it does not protect files on UNC shares — [Microsoft Learn](https://learn.microsoft.com/en-us/windows/security/operating-system-security/virus-and-threat-protection/microsoft-defender-smartscreen/). So an unsigned exe from a fresh zip will show a warning on first run for any judge who downloads it; the fix is a code-signing certificate with reputation, not available in a day. Mitigation is a line in the itch page: "Windows may warn: More info, Run anyway".
- Long paths: MAX_PATH is 260; the Win32 file functions lift it only if the registry value `HKLM\SYSTEM\CurrentControlSet\Control\FileSystem LongPathsEnabled=1` is set and the application manifest has `longPathAware`; so a judge extracting to a deep folder can hit 260 characters regardless of the game — [Microsoft Learn](https://learn.microsoft.com/en-us/windows/win32/fileio/maximum-file-path-limitation). The longest staged path today is under `AsCharged/Plugins/DLSS/Binaries/ThirdParty/Win64/nvngx_dlssd.dll` and `AsCharged/Binaries/Win64/DML/x64/DirectML.dll` (about 70 characters below the extraction root); the zip has one top folder (`package.ps1:118`). A deep extraction path of 180 characters is therefore the failure threshold (estimate from those lengths).
- Zip: `package.ps1` writes entries with `/` separators and `CompressionLevel.Optimal` through .NET `ZipArchive` (lines 108-125); the result is a standard deflate zip.

### Inferences
- Add to the pre-upload test: extract with Windows Explorer ("Extract All") into a path under a folder named with non-ASCII letters and about 120 characters deep, and run; extract once with 7-Zip. These two catch most judge-side faults. Not verified against sources for non-ASCII user names; see gaps.

### Gaps
- No source found for how UE 5.9 or the NGX/DLSS libraries behave with a non-ASCII Windows user name (the Saved folder would be under it); the web search budget ended before that was checked. Antivirus false-positive behaviour for Unreal exes: no source found.

## P2-L. Shipping on a preview or freshly released engine version

### Cited Findings
- Local fact: the installed engine reports 5.9.0, changelist 60351404, `IsPromotedBuild: 1`, branch `++UE5+Release-5.9` (`Engine/Build/Build.version`); the project's NVIDIA DLSS plugin is 8.7.2 with `EngineVersion: 5.9.0`, and the project's own Target.cs comment says the plugin "was built for 5.8" and prints enums with `%d` (so format-string validation is switched off, `AsCharged.Target.cs:12`).
- Epic staff on preview versus final (UE 5.8 thread, translated from Japanese): the difference cannot be stated in general; a preview generally has no major feature additions or changes before the final; many customers test new features on preview and migrate fully after the final — [Epic forum](https://forums.unrealengine.com/t/ue5-8-preview-5-8/2731585).
- Community guidance (search summaries, not Epic migration docs): do not upgrade a few weeks before shipping; package immediately after an upgrade and run the cooked build; keep a separate test branch and benchmark representative maps — [Unreal Community Wiki](https://unrealcommunity.wiki/tips-on-upgrading-to-new-engine-verision-acp2ejnq).
- Documented hazards found in this pass, by version: `r.PSOPrecache.ProxyCreationWhenPSOReady` and `...DelayStrategy` deprecated in favour of `r.PSOPrecache.ProxyCreationStrategy` (5.9 source); `r.PSOPrecaching.WaitForHighPriorityRequestsOnly` replaced by `r.PSOPrecaching.MinPriorityForActivePrecacheRequests` (5.9 source) — so any 5.x tutorial or doc that names the old variables is stale for 5.9; Zen cooked store on by default in 5.9 (`BaseGame.ini:95`) and Zen-related Bink file loss reported on 5.6.1 and 5.7 (pass 1); `r.RayTracing.Culling` help text contradicts its code default (3) in 5.9; GPU hangs in Lumen HWRT and VSM reported on 5.7.4; an incremental-GC packaged-build warning fix targeted at 5.9 (pass 1); NVIDIA PSO driver-cache change that broke `-clearPSODriverCache` fixed in 5.6 (pass 1).
- Epic's 5.9 release notes page (fetched) lists new features only (Lumen World Cache needing hardware ray tracing, Nanite culling changes, AVBOIT, VSM debugging views); it has no known-issues list on that page.

### Inferences
- How teams hedge, from the sources and the project's own practice: keep a tagged known-good build (the project has `fallback-nov12-complete`); package after every engine-facing change; keep the last zip that passed a clean-folder run; keep the engine-version-specific plugin (DLSS) behind an optional switch with a fallback (`Optional: true`, `AC_WITH_DLSS`), which the project already does; avoid experimental features (incremental GC, Lumen World Cache, AVBOIT) in the final build.

### Gaps
- No Epic document on "shipping on a preview". Whether this 5.9.0 install is a preview or a release cannot be settled from `Build.version` alone (it says promoted build, release branch).

## P2-M. What first-run players of small Unreal games complain about most

### Cited Findings (limited)
- Shader-compile stutter on the first launch or first sight of an effect; Epic's own explanation is that the engine needs a shader it has not compiled and rendering halts while the driver finishes; precaching and bundled caches are Epic's answers — [Epic tech blog](https://www.unrealengine.com/tech-blog/game-engines-and-shader-stuttering-unreal-engines-solution-to-the-problem) (search result summary).
- Start-up crash with DirectX 12 on a first launch, with the old workaround "launch with DX11 first" (an Epic tracker entry), and a startup crash tied to an incomplete cache, fixed by deleting cache files — [UE-71810](https://issues.unrealengine.com/issue/UE-71810), [article](https://thegeekpage.com/fix-dawnwalker-ue5-pso-cache-crash-on-startup/) (search summaries).
- Missing runtime libraries on a clean PC: general advice on shader-worker crashes lists reinstalling DirectX and redistributables (forum list; not an indie-specific cause) — [Epic forum](https://forums.unrealengine.com/t/crash-with-shader-worker-on-ue-5-1/726651).
- SmartScreen warning on an unsigned download (Microsoft Learn, P2-K).

### Inferences
- The project's own record matches this list: a first launch that ran at 8 fps for 40 s (DefaultEngine.ini:13-14), a window-mode crash (fixed), and a start-up crash of the loading card (symbolize.py header). The first minute is where small Unreal games lose players; the P2-B item 8 test and a loading card that waits on `FShaderPipelineCache::NumPrecompilesRemaining()` address it directly.

### Gaps
- I did not find a corpus of player complaints (reviews, forum counts); the web search budget ended. The list above is from Epic and Microsoft pages and from this project's own history, not from a survey of players.


## P2-N. Pre-upload checklist (drawn from the sources above and the project's own scripts)

Each line names its source in brackets. Items marked (estimate) have no source beyond reasoning.

1. Build with `tools/package.ps1 -Config Shipping -ZipName <TeamName_GameName>`; never `-NoCleanStage` [project rule, `package.ps1`]. The script checks 1,000,000,000 bytes (warning at 900,000,000) [`package.ps1:126-127`]; today's zip is 693 MB (`Packaged/AsCharged/Dev_AsCharged.zip`), so it must be re-zipped under the required name.
2. Keep beside the zip: a copy of `AsCharged/Binaries/Win64/AsCharged-Win64-Shipping.pdb` and the SHA-256 of the zip, because `-nodebuginfo` leaves no symbols in the package and the next build overwrites the PDB [`package.ps1:78`, `tools/symbolize.py`].
3. Check the staged tree: `AsCharged.exe`, `AsCharged/Binaries/Win64/AsCharged-Win64-Shipping.exe`, `AsCharged/Content/Paks/AsCharged-Windows.{pak,ucas,utoc}` and `global.{ucas,utoc}`, `AsCharged/Plugins/DLSS/Binaries/ThirdParty/Win64/nvngx_dlss.dll`, `Engine/Extras/Redist/en-us/vc_redist.x64.exe`, `AsCharged/Content/Fonts/*` [current staged listing].
4. Extract with Windows Explorer ("Extract All") into a folder with a non-ASCII name and a long path, run; extract once with 7-Zip, run [MAX_PATH 260 and the `LongPathsEnabled` plus `longPathAware` rule, Microsoft Learn; non-ASCII behaviour unverified].
5. Run on a PC with no engine, no Visual Studio, and nothing of the project; if possible a fresh Windows Sandbox or account [Epic PSO page tells to approximate a consumer PC; the project's `smoke.ps1` extracts to a clean folder].
6. Delete `%LOCALAPPDATA%\AsCharged\Saved\Config` first so the benchmark and first-launch path run (as `selfplay.ps1:35` does); also run once with `-clearPSODriverCache` so the driver cache cannot hide missing PSOs [Epic PSO page].
7. During that first run record the first 60 s: frame time, and the numbers the game already writes at the end (`pipelines made on demand`, `pipeline stalls`) [`ACGameMode.cpp` EndPlay]. Compare with the Nov 12 figure of 8 fps for 40 s [DefaultEngine.ini:13-14].
8. Run to the end card with `-windowed -ResX -ResY` and `-ACAutoPlay -ACAutoShots -ACAutoQuit` (silent: add `-nosound` and `-RenderOffScreen`) and check `Saved\Crashes` for new folders [`selfplay.ps1:42`, `smoke.ps1:69`, the project's silent-run note]. In a Shipping package `-ExecCmds`, `-vsync`, `-novsync` do nothing [`UnrealEngine.cpp` ~2548-2562].
9. Window checks the project has already been bitten by: Alt+Enter, F11, change of window mode and resolution from the settings page, Alt+Tab away and back, a second monitor, HDR on and off [DefaultInput.ini:64-65; `ACSettings.cpp:739`].
10. Ray-tracing checks: run with ray tracing options Off, On, On with hit lighting; run `-d3d11` once and `-sm5` once; confirm no object missing in the first 40 s [P2-B, P2-I].
11. VRAM: watch dedicated GPU memory in Task Manager through the longest beat on the 8 GB laptop; it must stay below the card's size with margin [Epic GPU-crash page, pass 1].
12. Remote session check (estimate): connect by Remote Desktop and turn the mouse; if look is dead, tell the judge to use a local session [P2-G].
13. Confirm the DLSS fallback: start with the plugin folder removed from a copy of the package and confirm the game still runs on the engine upscaler [`AsCharged.Build.cs:51-54`, `ACUpscale.cpp`].
14. Put a line on the itch page about the Windows "More info, Run anyway" warning for an unsigned download [SmartScreen, Microsoft Learn].
15. Keep the fallback tag build and the last passing zip until after judging [`fallback-nov12-complete`; hedging in P2-L].

## P2-O. Ranked lists

### The ten most valuable small changes (each under about two hours)

| # | Change | Exact how | Cost | Failure it prevents |
|---|---|---|---|---|
| 1 | A/B three ini lines in one package to find why things vanish | `[ConsoleVariables]` in DefaultEngine.ini: `r.PSOPrecache.ProxyCreationStrategy=2` (read-only, needs restart), `r.RayTracing.Culling=0`, `r.RayTracing.UseReferenceBasedResidency=0`; then first-launch recording with `-clearPSODriverCache` and `Saved\Config` cleared; keep what removes the vanishing | 1 h plus one package | Objects absent for the first seconds or missing from reflections (P2-B items 1, 2, 8) |
| 2 | Make the five static raw `UObject` pointers safe | `ACDirector.cpp:425, 2267, 3453`, `ACPlayer.cpp:1490, 1531`: load once into a `UPROPERTY() TObjectPtr<>` of an owned object, or `AddToRoot()` | 30-60 min | A crash or invisible effect after the first GC (every 61 s in the package) |
| 3 | Stamp the build and keep symbols | Set `ProjectVersion` in DefaultGame.ini per build and print it in the existing launch note; copy the PDB and SHA-256 next to each zip | 20 min | A stranger's crash that cannot be named or resolved |
| 4 | Make `smoke.ps1` a true first-launch test | In `tools/smoke.ps1` set aside `Saved\Config` as `selfplay.ps1` does; add `-nosound`; add a second extraction root with a non-ASCII, deep name | 30 min | A "clean" run that was not clean (benchmark path never tested) and path-length faults |
| 5 | Test Alt+Enter and F11 in a package, and remove them if they fail | One package run; if it fails set `bAltEnterTogglesFullscreen=False`, `bF11TogglesFullscreen=False` (DefaultInput.ini:64-65) and use only the settings page | 15 min per test | A repeat of the window-mode crash through a path the Nov 14 fix does not cover |
| 6 | Stop the integrated-GPU wake on hybrid laptops | `[ConsoleVariables] r.D3D12.ProbeCandidateAdaptersOnly=1` (ReadOnly; 5.9) | 10 min plus a timing run | A start-up stall of about 0.5 s on the game thread on laptops with an idle iGPU |
| 7 | Preload before first use | Hold `NS_Water`, `NS_Steam` and the bullet-hole material in an owned `UPROPERTY`; call `SetForceMipLevelsToBeResident(10.f)` on hero textures during the loading card; avoid `LoadObject` at first use in `ACDirector.cpp` and `ACPlayer.cpp` | 1-2 h | A hitch at the first sink, steam or shot |
| 8 | Move the GC off the film | `GEngine->ForceGarbageCollection(true)` at the loading card and at beat boundaries; `gc.TimeBetweenPurgingPendingKillObjects` raised in `[/Script/Engine.GarbageCollectionSettings]` (value to measure) | 30-60 min | A 20-60 ms hitch mid-fight; also fewer GC-time surprises |
| 9 | Log what the judge's PC chose | Add to the existing launch note: `sg.GlobalIlluminationQuality`, `sg.EffectsQuality`, `r.RayTracing.Geometry.SkeletalMeshes`, `r.RayTracing.Culling`, `IsRayTracingEnabled()`, GPU name and VRAM | 30 min | A look or a missing-object report from a stranger that cannot be explained (low GI level removes skeletal meshes from RT; effects level 2 halves particles) |
| 10 | Itch page note and file hygiene | Add the SmartScreen line, name the zip `TeamName_GameName`, drop `vc_redist.arm64.exe` only after a clean-folder run proves nothing needs it | 20 min | A judge who stops at the Windows warning; a wrongly named upload |

### The ten most valuable larger changes (hours to a day)

| # | Change | Exact how | Cost (doubled) | Failure it prevents |
|---|---|---|---|---|
| 1 | Loading card that waits for pipelines and a warm-up pass | Keep the card until `FShaderPipelineCache::NumPrecompilesRemaining()` is 0 (also `r.PSOPrecaching.MinPriorityForActivePrecacheRequests` to count only what matters); render every beat's materials and Niagara systems once, hidden, during the card | 4-8 h | The 8 fps first 40 s and late PSO hitches in the first minute |
| 2 | Bundled PSO cache for the film | Looman's recipe in pass 1: `NeedsShaderStableKeys=true`, `r.ShaderPipelineCache.Enabled=1`, `-logPSO -clearPSODriverCache` run at each scalability level, `ShaderPipelineCacheTools expand`, re-package; confirm with `stat PSOPrecache` | 6-10 h | Residual hitches that precaching misses (Epic and Looman report precaching is not complete) |
| 3 | Audit the ray-tracing scene on the packaged build | Test package with the console: A/B culling, residency, `r.RayTracing.Nanite.Mode`, Fallback Relative Error 0 on key props, `r.Lumen.Visualize.CardPlacement 1`; ship the fixed ini | 4-6 h | Objects missing from reflections and GI (P2-B) |
| 4 | Crash marker and safe mode | Write a marker file at start-up, delete it on clean exit; if it exists at the next start, lower quality, switch off hardware RT (`r.Lumen.HardwareRayTracing 0`) and say so on the card | 3-5 h | A crash loop for a judge whose GPU or driver crashes in RT (5.7 reports of device-hung in Lumen HWRT and VSM) |
| 5 | An 8 GB VRAM pass | Task Manager and `stat`-style numbers in a Test build across the film; tune `PoolSizeVRAMPercentage`, `r.Shadow.Virtual.MaxPhysicalPages`, `r.LumenScene.SurfaceCache.AtlasSize` | 3-6 h | Out-of-video-memory crashes and texture blur on 8 GB cards |
| 6 | The compatibility path | Test `-d3d11`, `-sm5`, a GPU without ray tracing; for D3D11 show a plain message or a reduced look instead of an unlit Substrate picture | 3-6 h | A judge on an older GPU seeing a wrong-looking game or a refusal to start |
| 7 | Development-package stress run | `-VERIFYGC`, `gc.TimeBetweenPurgingPendingKillObjects 5`, `-stompmalloc` (Development only), run the film and quit three times | 2-4 h | Dangling pointers and teardown crashes that Shipping hides |
| 8 | Aspect and DPI pass | 16:9, 16:10, 21:9, 32:9, 4K; Windows scaling 100%, 150%; second monitor | 3-5 h | A cut off or mis-scaled HUD and cards for judges with unusual monitors |
| 9 | Remote and focus input pass | Remote Desktop session test; `IsRemoteSession()` fallback look; Alt+Tab and controller disconnect; device-following prompts through `OnInputHardwareDeviceChanged` | 2-4 h | Dead mouse look under remote play; stuck input after focus loss; wrong key prompts |
| 10 | A diagnostic Test package for the human | `tools/package.ps1 -Config Test` (logs and console on) with `-gpucrashdebugging` for the laptop; for a Shipping log build, `bUseLoggingInShipping=true` plus `bOverrideBuildEnvironment=true` is an engine-module recompile (hours, untried) | 2 h (Test) or a day (Shipping logs) | A crash on a stranger's PC that leaves only a minidump |

## P2-P. Summary of what was and was not sourced in pass 2

Sourced from the engine on disk (exact for 5.9.0): PSO precaching defaults and the 5.9 deprecations; ray-tracing culling, residency, skeletal and Nanite proxy defaults and the scalability tables that remove skeletal meshes from the RT scene; GC cvars and verification switches; allocator and Shipping-only switch gating; Shipping macros (`Build.h`); logging and checks target flags and their unique-build-environment requirement; crash folder, minidump kinds and `-fullcrashdump`; RHI selection and fallback; ray-tracing check APIs; adapter selection, hybrid-GPU exports and the 5.9 probe switch; window-mode, resolution, VSync, frame-cap, HDR defaults; benchmark thresholds; streaming pool logic; `-UserDir`; raw-input RDP gating; device-change input APIs; packaging properties and compression defaults.

Sourced from web pages fetched this pass: Epic Lumen, VSM, Insights, Gauntlet and Enhanced Input docs; Microsoft Learn on SmartScreen and long paths; Epic forum threads on RT shadow holes, 5.7.4 device-hung, and preview versus final.

Not sourced (listed as gaps above): player complaint corpus; non-ASCII user name behaviour and antivirus false positives; DPI handling for the Canvas HUD; stat-command list for Test builds; Reflex and frame generation (not in the installed plugins: the DLSS plugin is Super Resolution, Ray Reconstruction and DLAA only, its Streamline common plugin points to separate feature plugins); a sanitizer option for Windows; Epic guidance on shipping on a preview; per-effect GPU millisecond costs for this project (must be measured).
