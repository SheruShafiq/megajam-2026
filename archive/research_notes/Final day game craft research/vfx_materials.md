# Real-time VFX and material craft in Unreal Engine 5 (Niagara and materials) for a stylised cinematic action game

Research method and honesty note. Epic's documentation site (dev.epicgames.com) returns only a table of contents to the fetch tool, and the old docs.unrealengine.com host returned 403, so most primary-doc claims below come from search-result excerpts of Epic's pages, Epic API/Python pages, and forum/community posts. Every "Cited Findings" line has a link. Under "Inferences" I put (a) logical conclusions from the cited lines and (b) how-to material from general engine knowledge that I could NOT verify this session; those are marked "[unverified]" and should be tested before being relied on. No finding here was verified against UE 5.9 itself; version tags give the version the source discusses. Search results mention 5.8 exists (a 5.8.1 bug report), so 5.9 is two versions past the 5.7 documentation.

Project facts read (read-only): `make_fx.py` builds Niagara through an MCP tool layer (`AddModule`, `set_input`, `GetStackIssues`, `ApplyStackIssueFix`), uses CPU emitters with the engine's `Collision` module, and records that the light renderer (`/Script/Niagara.NiagaraLightRendererProperties`, radius 100, colour up to 30x) "lit nothing in the game's view in three tests" (make_fx.py lines 358 and 409-411).

---

## 1. Why Niagara's light renderer lit nothing, and how to get embers to light the scene

### Takeaway
No source gives one confirmed cause. The documented constraints are: CPU simulation only, the radius comes from a binding (and `Radius Scale` multiplies it), "Affects Translucency" is a flag, lights are an exposure risk, and the light renderer does not appear to light Niagara fluids. For a one-day deadline the safe route is a handful of pooled point lights driven from C++ (the project already has `ClashLight`), with the renderer kept as a diagnostic target.

### Cited Findings
- `Radius Scale` is a float that multiplies each particle's light radius; a separate radius binding supplies the per-particle value. If the light is faint or small, check both — [Epic C++/Python API for NiagaraLightRendererProperties (5.1)](https://docs.unrealengine.com/5.1/en-US/PythonAPI/class/NiagaraLightRendererProperties.html), summarised via search.
- `Color Add` is a static colour offset applied to every rendered light; `Affects Translucency` controls whether the renderer's lights affect translucent surfaces; the render-module reference advises creating only a few particle lights because cost rises with their size and count — [Niagara render module reference](https://dev.epicgames.com/documentation/unreal-engine/render-module-reference-for-niagara-effects-in-unreal-engine).
- Epic's docs warn the light renderer "can cause issues with exposure particularly when used on the primary light on a scene, as such its usage should be limited" — as quoted in the search summary of [the Lumen and Niagara light renderer thread](https://forums.unrealengine.com/t/lumen-and-niagara-light-renderer-values-not-working-in-cinematics/250993) (the quote comes from the docs; the thread itself reports radius settings not working in cinematics with Lumen, with no resolution shown).
- A forum user reports the Light Renderer is not compatible with a GPU sim and works once the emitter is CPU; no Epic reply seen — [Possible to use Niagara Light Renderer with GPU particle sim?](https://forums.unrealengine.com/t/possible-to-use-niagara-light-renderer-with-gpu-particle-sim/724464).
- A thread reports the light renderer does not light Niagara fluids (a different case from ours) — [Niagara Light Renderer option does not light Niagara fluids](https://forums.unrealengine.com/t/niagara-light-renderer-option-does-not-light-niagara-fluids/2532126).
- Translucent particles going unlit was fixed by one user by raising `r.TranslucencyLightingVolumeOuterDistance` (from about 6000 to 10000) — [forum thread listed in the same search](https://forums.unrealengine.com/t/niagara-smoke-particles-turn-black-unlit-in-distance/475469). Relevant only to lighting particles, not to lights from particles.

### Inferences
- The project's emitters are CPU, so the GPU limitation is not the cause there.
- Because the film is exposed so mid grey is 5, a light that is correct in a normal-exposure scene can be 5 to 20 times too weak. The test used "up to 30 times brighter" colour, so brightness alone may not be the cause; look at radius binding first.
- [unverified, from engine knowledge] The light renderer reads particle attributes `LightRadius`, `LightExponent`, `LightEnabled`, `LightVolumetricScattering` and `Color` (bound in the renderer's "Radius Binding", "Color Binding" etc.), not `SpriteSize`. If the emitter never writes `Particles.LightRadius` the binding may read zero. Diagnostic in order: (1) set the renderer's Radius Binding explicitly to a value you write each frame (e.g. a Set Parameter module writing `Particles.LightRadius = 300`); (2) set `Radius Scale` 3 and `Color Add` to a large constant such as (50,25,8) to prove any light appears; (3) confirm the renderer's emitter is not culled (bounds fixed, see section 6); (4) put the emitter on a one-particle looping test system placed near a wall; (5) test with the player camera, not a scene capture (the project notes offscreen captures lack Lumen history). Time-box 30 minutes; if still dark, use the fallback.
- Fallback that is certain to light: pool 4 to 6 `UPointLightComponent`s in C++ (spawn cost paid at level start, intensity set each tick from the same curve as the ember's alpha, shadows off, attenuation radius 150 to 250 cm, intensity in the film's units). Cost: 1 to 2 hours. Frame cost: unshadowed small point lights are cheap on a 4060 but under Lumen each still contributes to screen traces; keep under about 8 live at once [estimate].
- A sprite-only "fake light" also reads well at this exposure: a large additive soft-disc sprite on the floor under the ember (a light pool decal), 10 minutes of work, zero lighting cost [estimate].

### Gaps
- No source found stating why a CPU light renderer lit nothing under Lumen in a game view in 5.7 to 5.9; the Epic page fetch failed. A bug-tracker search (issues.unrealengine.com) for "Niagara light renderer" returned UE-298302, UE-306697 and UE-318661 in the results, but I did not open them, so I cannot say whether they apply.
- Whether light renderer lights are "simple lights" that Lumen ignores for GI: not confirmed.

---

## 2. Principles of effects that read (timing, shape language, hierarchy, layering)

### Takeaway
Sources agree on very short flashes (1 to 2 frames in a realistic setting) and on keeping effects simple so combat stays readable; deeper principle material lives in GDC VFX Bootcamp talks I could only confirm by title, not content.

### Cited Findings
- On realtimevfx a muzzle flash in a realistic setting only needs about 1 to 2 frames on screen; the thread also recommends separate first-person and third-person flashes and building some elements as disposable — [Wondering how good muzzle flashes are made](https://realtimevfx.com/t/wondering-how-good-muzzle-flashes-are-made/13540).
- Randomising the starting flipbook frame gives variation between repeated flashes — [Flipbook Frame offset on muzzle flashes](https://realtimevfx.com/t/flipbook-frame-offset-on-muzzle-flashes-for-greater-variations/28301).
- A commercial production blog gives 50 to 150 ms for handgun flashes and 100 to 300 ms for rifles (low-authority, commercial) — [mycreativefx blog](https://mycreativefx.com/blog/muzzle-flash-vfx-realistic-gunfire-effects-for-action-films-production-guide).
- GDC Visual Effects Bootcamp includes talks on the 12 principles of animation applied to VFX ("Zip! Thwack! Ping!"), on artistic principles for VFX, and on art-directing VFX for stylised games; I could confirm titles only — [Zip! Thwack! Ping!](https://gdcvault.com/play/1025301/contactUs), [Artistic Principles](https://www.gdcvault.com/play/1024439/Visual-Effects-Bootcamp-Artistic-Principles), [Art Directing VFX for Stylized](https://gdcvault.com/play/1024715/Art-Directing-VFX-for-Stylized).
- A write-up notes that effects fail when they take too much attention from the player, and that Overwatch effects were kept simple to hold frame rate and gameplay readability — [VFX Apprentice](https://www.vfxapprentice.com/blog/creating-vfx-style-guides-for-games), [Game Developer video summary](https://gamedeveloper.com/art/video-applying-artistic-principles-to-vfx-design-for-games).
- Rage 2 Bootcamp session covers using colour to give effects an identity — [GDC Bootcamp page](https://gdconf.com/news/learn-epic-nvidia-riot-gdc-2018s-visual-effects-bootcamp).

### Inferences
- [unverified, craft knowledge] Timing template for the bullet cut at 60 fps: anticipation (the eye flare tell, already built) 6 to 12 frames; impact flash 1 to 3 frames at the brightest value in the image; sparks 12 to 30 frames; embers and smoke 40 to 90 frames; distortion ring 8 to 12 frames (project ring is 0.2 s, about 12 frames: fine). Shape language: sharp, radial, star-like for the strike; round and soft for dissipation; a silhouette that survives at thumbnail size.
- [unverified] Layer stack for a strike: (1) flash core, 1 to 3 frames, white; (2) streak sparks, hot to cool colour over life; (3) heavier bouncing sparks; (4) smoke or dust, dim and short; (5) light (pooled); (6) distortion; (7) decal or mark that persists briefly. Make value rank explicit: flash > sparks > ring > smoke. At this exposure give the flash colour 40 to 90 (the existing script already does) and let smoke sit near 1 to 2 so it is read as dark.
- Stylised timing: hold the peak a frame or two longer than realistic, then cut the tail short; asymmetric ease (fast in, slower out). Hit-stop (a 2 to 5 frame freeze of the characters, with the effect continuing on its own time) makes impacts read; see section 4 on custom time dilation.

### Gaps
- No slide-level content of the GDC talks was retrievable (vault pages showed login walls), so no specific frame counts attributable to a named artist beyond the above.

---

## 3. Hit and weapon effects (flashes, sparks, trails, slashes, shockwaves, tracers, decals)

### Takeaway
Ribbon trails are smoothed mainly by tessellation, UV behaviour is set by the ribbon UV distribution mode and the age-offset mode, and distortion should be done as a translucent material with a refraction normal or a scene-texture UV offset, accepting that translucents do not appear in what they refract.

### Cited Findings
- Ribbon renderer properties: Tessellation Factor 1 to 16; Tessellation Angle 1 to 180 degrees (smaller means more tessellation; 0 means maximum); Width Segmentation Count 1 to 16; Screen Space Tessellation adapts the factor to screen coverage — [UNiagaraRibbonRendererProperties API](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/Niagara/UNiagaraRibbonRendererProperties) (names differ by version: 4.26 lists a separate Tessellation Mode, 5.0 lists the factor and angle directly — [4.26 Python page](https://docs.unrealengine.com/4.26/en-US/PythonAPI/class/NiagaraRibbonRendererProperties.html), [5.0 Python page](https://docs.unrealengine.com/5.0/en-US/PythonAPI/class/NiagaraRibbonRendererProperties.html)).
- UV distribution: "scaled uniformly" gives each segment an equal UV share; the segment-length mode spaces UVs by length; `UV0AgeOffsetMode` offsets UV0 by particle age for smooth texture motion as points are added and removed — [ENiagaraRibbonUVDistributionMode API](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/Niagara/ENiagaraRibbonUVDistributionMode), [UV settings struct](https://docs.unrealengine.com/4.27/API/Plugins/Niagara/FNiagaraRibbonUVSettings/index.html).
- A user found tessellation was the main way to get a smooth ribbon, and that raising ribbon width can stretch the texture instead of widening the sampling area; width scales around the ribbon's midpoint — [realtimevfx ribbon thread](https://realtimevfx.com/t/niagara-how-to-keep-a-ribbon-facing-a-direction-in-local-space-without-loosing-the-trail/12863), [forum, ribbon width centre](https://forums.unrealengine.com/t/how-to-change-the-center-point-of-ribbonwidth-in-niagara-system/1846618).
- A curved-weapon trail question on realtimevfx exists (blade-of-chaos-style trail), no answer retrieved — [thread](https://realtimevfx.com/t/help-does-anyone-know-how-to-create-blead-trial-based-on-cureved-weapon-like-blades-of-chaos-in-ue/18662).
- Epic's refraction guide says refraction suits heat haze, large-explosion distortion and energy effects; IOR is the only physically based refraction method, the others being game hacks (forum summary); a circular shockwave is a Translucent Unlit material wired into Refraction — [Using Refraction in Unreal Engine](https://dev.epicgames.com/documentation/unreal-engine/using-refraction-in-unreal-engine), [forum: refraction distortion](https://forums.unrealengine.com/t/how-to-use-refraction-to-get-a-distortion-effect/294180).
- Post-process materials can read colour via the SceneTexture expression with PostProcessInput0; "SceneColor may not give the right results"; scene colour does not include translucency; separate translucency is another input — [Post Process Materials (current docs)](https://dev.epicgames.com/documentation/unreal-engine/post-process-materials-in-unreal-engine?lang=ko), [forum: inject PP between opaque and translucent](https://forums.unrealengine.com/t/inject-post-process-material-between-the-opaque-and-translucent-rendering-pass/107234).
- A refracting translucent surface does not distort other translucent surfaces behind it the way it distorts opaque ones — [forum thread](https://forums.unrealengine.com/t/refraction-translucent-surface-not-refracted-right-through-other-translucent-surface/5180).
- A bug report on a 5.8.1 D3D12 build: with Substrate and alpha output enabled, a translucent material using the IOR refraction method writes alpha 1.0 into a scene capture — [UE 5.8.1 thread](https://forums.unrealengine.com/t/ue-5-8-1-d3d12-rough-refraction-destroys-the-scene-capture-alpha-channel/2753870). Relevant only if scene captures are used.
- Cheap post-process-only refraction is discussed on realtimevfx — [Cheap refraction (Post Process only)](https://realtimevfx.com/t/unreal-engine-cheap-refraction-post-process-only/6654).
- Third-party plugin "StencilWorks" addresses CustomDepth/Stencil jitter after TSR (not Epic) — [StencilWorks docs](https://stencilworks.pages.dev/index.print).

### Inferences
- The project's bent-air ring is a sprite material (`M_FXBentAir`) taking a screen offset; keep it as is. If the ring clips or shows no distortion on translucent things (steam, sprites), that is the documented translucency limit, not a bug.
- [unverified] Sword trail recipe on the ribbon renderer: Ribbon UV Distribution = by segment length for a tiled streak texture, or scaled uniformly for a one-pass gradient; set `UV0 Age Offset Mode` so the texture scrolls with age; Tessellation Factor 8 to 16 and Angle about 15 to 30 degrees (the swing arc is fast, so low sample counts show corners); drive `RibbonWidth` from a curve over normalised age (thin at the tip, fat mid, zero at the tail) and drive alpha by speed (blade speed in cm/s divided by a max, saturated) so slow movements leave no trail. Spawn ribbon points on a fixed distance (Spawn Per Unit) rather than per second so slow moves do not stack points. Material: Additive or Translucent unlit, texture panned along U by `Particles.NormalizedAge`, colour 5 to 15 for this exposure.
- [unverified] Slash as mesh effect: an open arc mesh (cylinder segment) with a stretched noise texture panned in U, a dissolve driven by a Dynamic Parameter, a 2 to 4 frame life, scale animating outwards then freezing. Cheaper than ribbons for a single hero swing and more controllable for shape.
- [unverified] Parry or clash flash: 2-frame white star sprite (scaled 1 then 1.6), a ring that expands fast and fades by life^2, 8 to 20 sparks, point light for 3 frames. Differentiate clash (cold white) from flesh hit (nothing or brief red) by colour.
- [unverified] Hit sparks by material: metal = long thin stretched streaks, high count, orange-white, bounce; stone = fewer, dusty chunks plus a puff; wood = splinters (mesh particles) and no sparks; flesh = no sparks (see section 9). Use a user parameter `Material` (int) to select spawn counts in one system rather than separate systems.
- [unverified] Custom time dilation: an effect that should ignore hit-stop uses Niagara's Age Update Mode, or the system's "Tick Behaviour / Custom Time Dilation" property so it runs on real time while the actor's dilation is near zero; verify the exact property name in 5.9.
- [unverified] Tracers and near-miss streaks: a stretched additive sprite (Velocity Aligned) or a short ribbon of 2 points with fade; for near misses, spawn a 2-frame streak plus a small whoosh sound at the closest approach point on the camera line. Shell casings: mesh particles with `Collision` module, restitution 0.3, tumbling rotation rate, 2 s life; a sound on first bounce through an event handler.
- [unverified] Decals: DBuffer decals (project setting) for bullet holes and scorch; fade-out by decal `Fade Screen Size` and a lifetime from C++; 5 to 20 decals alive is cheap; keep to unlit-looking dark marks.
- Distortion cost: translucent full-screen-sized refraction costs fill rate; keep the ring sprite small (80 cm now) and short-lived. Alternative with no sorting issue: a post-process material blended in the "After Tonemapping" or "Before Translucency" location, masked by a screen-space circle, driven by a Material Parameter Collection. Work: 1 to 2 hours; cost is one full-screen pass [estimate].

### Gaps
- No Epic source retrieved for ribbon "fading by speed" or for custom time dilation in Niagara; both are from engine knowledge only.
- No source with tested frame-times for refraction on a 4060.

---

## 4. Niagara in depth (CPU vs GPU, collision, ribbons, mesh particles, events, data channels, lightweight emitters, scalability)

### Takeaway
CPU emitters are required for the light renderer and for reading particles from gameplay; GPU collision by depth buffer sees only what is on screen, distance-field collision needs mesh distance fields, and ray-traced collision is experimental. Lightweight (stateless) emitters arrived in 5.4 for cheap fixed-function effects.

### Cited Findings
- GPU collision modes listed in the docs index: CPU, GPU depth buffer, distance field, ray traced, analytic — [Niagara GPU collision page title list](https://dev.epicgames.com/documentation/en-us/unreal-engine/niagara-gpu-collision-in-unreal-engine) (content not retrievable; list from the page's table of contents only).
- Depth buffer collision "is limited to the camera's view" and is low accuracy — [forum: distance field collision issue](https://forums.unrealengine.com/t/niagara-gpu-distance-field-collision-issue/235519) as summarised by search.
- Distance field collision needs mesh distance field generation enabled (project setting and per mesh), and `Bounce` greater than 0 is needed for a ricochet — [bugnet.io guide](https://bugnet.io/blog/fix-unreal-niagara-distance-field-collision-no-hit) (low-authority, reads as generated; treat with caution).
- A landscape appeared black in the mesh distance field visualiser and depth-buffer mode was the only mode that worked for that user — [polycount thread](https://polycount.com/discussion/comment/2776484).
- GPU particles ignored transparent materials in one report — [Reddit mirror](https://libreddit.winscloud.net/r/unrealengine/comments/1isnn2m/gpu_niagara_particles_not_colliding_with).
- Distance-field collision "falls through when too far" — [forum](https://forums.unrealengine.com/t/distance-field-collision-fall-through-when-too-far/2333740).
- Known bug: in split screen, GPU distance-field collision is evaluated against only the first view — [UE-366361](https://issues.unrealengine.com/issue/UE-366361).
- GPU ray-traced collision: experimental, uses hardware ray tracing, works for on-screen, off-screen and hidden emitters, asynchronous with one frame of lag, requires DX12 and hardware RT — [GPU Raytracing Collisions in Niagara](https://dev.epicgames.com/documentation/en-us/unreal-engine/gpu-raytracing-collisions-in-niagara-for-unreal-engine); and a thread on best practice for software and hardware ray tracing workflows exists — [forum](https://forums.unrealengine.com/t/best-practices-for-niagara-systems-to-handle-both-software-and-hardware-raytracing-workflows/2738564).
- Lightweight (stateless) emitters were introduced in 5.4, minimise or eliminate tick, are fixed-function (modules include Acceleration Force, Add Velocity, Curl Noise, Drag, Gravity Force, Initialize Particle), can be extended via C++, can be converted to and from stateful, and a pure stateless system is most performant — [Niagara Lightweight Emitters overview](https://dev.epicgames.com/documentation/unreal-engine/niagara-lightweight-emitters-overview).
- As of 5.6.1 stateless GPU compute cost is not shown per emitter in the Niagara Debugger; `stat NiagaraStateless` gives a combined view — [forum thread](https://forums.unrealengine.com/t/niagara-debugger-lightweight-stateless-emitters/2733793).
- Niagara Data Channels and the Niagara Fluids course exist (free course with four fluid FX setups): [80.lv: free Niagara Fluids course](https://80.lv/articles/free-niagara-fluids-course-for-unreal-engine/). The Data Channels doc page could not be fetched.

### Inferences
- The project's CPU sparks collide through the `Collision` module (traced against the world), so they are not bound by the depth buffer; this is the right choice for sparks that must hit the floor off-screen, at some CPU cost per particle. Keep CPU collision particle counts under roughly 100 to 200 live [estimate].
- [unverified] Choosing: CPU for under about 1000 particles, anything with collision events, light renderer, or gameplay readback; GPU for thousands (rain, dust, embers in a big fire) where depth-buffer collision against the visible floor is enough. Rain is a good GPU emitter with depth collision to spawn splashes.
- [unverified] Bounds and vanishing: set the emitter and system to Fixed Bounds (system Properties, "Fixed Bounds" with a box big enough for the effect, e.g. 2000 cm) when particles are far from the origin or when a bounds miscalculation culls the effect; also check `Cull` in the effect type and the Scalability "Max distance". Warm-up time (system property) pre-simulates for looping ambient effects such as fire and dust so they do not start empty; set 2 to 5 s. Determinism: set the system's random seed or use `Deterministic` on emitters when frames must repeat (important for video capture).
- [unverified] C++ spawn and pooling: `UNiagaraFunctionLibrary::SpawnSystemAtLocation(..., PoolingMethod = ENCPoolMethod::AutoRelease)` uses the engine pool; call once and use `SetVariableFloat/Vec3/LinearColor` for user parameters; `Auto Destroy` true. Pre-warm the pool at level start with `UNiagaraComponentPool` or by spawning each system once off-screen to avoid shader-compile and first-spawn hitches.
- [unverified] Data Channels (5.4+): a global named buffer that gameplay or other systems write into (e.g. one entry per bullet cut) and a Niagara system reads; useful for one fire system reacting to many sources. Lightweight to use but needs a data-channel asset; skip unless there is time.
- [unverified] Mesh particles: Mesh Renderer with a small mesh (shard, spark, paper) and `Particles.MeshOrientation`; enable "Override Materials"; GPUSceneUpdate cost rises with many meshes (see the forum post on high GPUSceneUpdate cost from Niagara meshes: [thread](https://forums.unrealengine.com/t/high-cost-of-gpusceneupdate-due-to-niagara-meshes/2656245)).
- [unverified] Sub-UV flipbooks: Sprite Renderer "Sub Image Size" (e.g. 8x8), Sub Image Blend enabled for smooth interpolation, motion vectors (Material "Motion Vector Texture" with a flipbook motion-vector map) for smooth slow frames; use `Sub UV Animation` module with `Start Frame` randomised.
- [unverified] Scalability: define an Effect Type per kind (sparks, smoke, fire) with Max Distance cull, `Significance` by distance, and per-quality overrides; the floor is a 4060 laptop so quality 'High' is fine; cull nothing the player must read.

### Gaps
- Official collision-mode limits could not be read (docs page blank); limits above come from forum posts of mixed quality.
- 5.7 to 5.9 Niagara release notes were not retrieved, so any change to data channels, stateless emitters (more modules via C++), or fluids after 5.6 is unknown.

---

## 5. Scripted authoring of Niagara and materials from Python or C++ editor code

### Takeaway
The Python/C++ surface is real but patchy: `NiagaraPythonEmitter` exposes upgrade-related data, a newer topology API exposes read-write spawn and update stacks, and the project already works around gaps with an MCP tool layer plus template systems and stack-issue fixes.

### Cited Findings
- Epic's versioning docs say Python is for upgrade scripts when the mapping between an old and a new module version is unclear — [Versioning modules and emitters](https://dev.epicgames.com/documentation/unreal-engine/versioning-modules-and-emitters-in-niagara-effects-for-unreal-engine).
- `NiagaraPythonEmitter` is a wrapper of an emitter stack; one forum user inspecting the source concluded it exposes no functions to access an emitter's modules from Python — [Niagara Python Emitter thread](https://forums.unrealengine.com/t/niagara-python-emitter/2540951), [class page](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/NiagaraPythonEmitter).
- A newer `NiagaraExt` topology API includes read-write emitter spawn and update stacks (run once at creation and once per frame) — [NiagaraExt EmitterTopology](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/NiagaraExt_EmitterTopology).
- The renderer properties classes (light, ribbon) are reachable by Python, with their properties documented — [NiagaraLightRendererProperties Python](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/NiagaraLightRendererProperties), [NiagaraRibbonRendererProperties Python](https://docs.unrealengine.com/5.0/en-US/PythonAPI/class/NiagaraRibbonRendererProperties.html).
- A forum thread asks how to create and configure new Niagara emitters from C++ (no confirmed full answer retrieved) — [thread](https://forums.unrealengine.com/t/create-and-configure-new-niagara-emitters-from-c/251583).

### Inferences
- The project's approach (add stock modules by asset reference, set their inputs, apply the editor's own stack fixes) is the most reliable path found; keep it. Gaps are handled by: template systems duplicated from engine content with exposed user parameters; renderer properties set by `set_editor_property`; material instances created and parameterised from Python (`MaterialEditingLibrary`: `create_material_expression`, `connect_material_expressions`, `set_material_instance_scalar_parameter_value`, `recompile_material` — [unverified], standard editor scripting names).
- [unverified] Known material scripting gaps: Substrate node graph creation from Python is limited; custom HLSL via a Custom node works (code string is a settable property); material functions can be called with `MaterialExpressionMaterialFunctionCall`. Material layers and layer blends are weaker to script than expressions.
- [unverified] Work-around for "no hand authoring": author one hero Niagara system and one master material by script, expose everything as user parameters and material parameters, and let all variants be parameter overrides (C++ `SetVariable*` and MIDs). This costs hours once and minutes per variant.

### Gaps
- No source confirmed which Niagara authoring calls remain missing in 5.9 (for example creating a Scratch Pad module, or setting curve data on a module input).
- The full NiagaraExt topology API behaviour was not tested.

---

## 6. Fire and smoke: a burning building, a struck match, a candle

### Takeaway
No single authoritative recipe was retrieved; community material supports flipbook flames with sub-UV, heat distortion, and Niagara Fluids for volumetric smoke and fire, but the lighting and cost data must come from the project's own tests.

### Cited Findings
- A free 12-video Niagara Fluids course covers volumetric smoke and fire with four complete setups and a flipbook round-trip workflow — [80.lv](https://80.lv/articles/free-niagara-fluids-course-for-unreal-engine/).
- A 12-minute UE5.1 video covers flames, smoke, fire debris and heat distortion in Niagara — [listing](https://www.espinoinsurance.com/video/o8ljEO7tzW4/Fire-Simulation-FX-in-Unreal-Engine-Niagara-in-12-minutes.html) (low-authority aggregator).
- Heat distortion in Niagara with a normal-map workflow has a community tutorial — [forum](https://forums.unrealengine.com/t/community-tutorial-vfx-de-distorsion-termica-para-fuego-en-niagara-de-ue5-flujo-de-trabajo-de-photoshop-y-mapa-normal/2835279).
- Niagara fluids can receive Lumen reflections but (per a user) cannot cast them; the light renderer does not light fluids — [thread](https://forums.unrealengine.com/t/niagara-light-renderer-option-does-not-light-niagara-fluids/2532126).
- SubUV explained for realtimevfx — [community tutorial](https://forums.unrealengine.com/t/community-tutorial-ue5-niagara-subuv-explained-quick-tutorial-for-realtimevfx/2843627).

### Inferences
- [unverified] House-fire recipe (all of it estimate): (1) flame layer: 8x8 flipbook sprites, additive, soft-particle depth fade, spawned along window and roof edges by a mesh surface location (skeletal/static mesh sampling), 30 to 60 particles per source, size 80 to 200 cm, life 0.8 to 1.5 s, colour from core white-yellow (20 to 40 at this exposure) to orange to dark red; (2) tongues: a few mesh flames (a cone mesh with a vertically panning noise texture, vertex offset by noise, opacity mask by gradient) at the roofline; (3) smoke: translucent lit sprites with a dark, slowly rising flipbook, 3 to 6 s life, `Lighting mode: Surface Translucency Volume` if lit, else unlit with a vertical gradient; (4) embers: GPU, 100 to 300 particles, curl-noise force, size 2 to 4 cm, life 2 to 4 s, additive; (5) heat haze: a distortion plane or a post-process mask above the flames (section 3); (6) glow through windows: emissive window material parameter driven by a Material Parameter Collection `FireIntensity` times a flicker curve; (7) light: 2 to 4 pooled point lights per face of the house, flicker by sum of two sines plus noise at 6 to 12 Hz, intensity 200 to 1000 cd units for the film's exposure [estimate]; (8) charring: a `Burn` scalar on the wall material (lerp base colour toward 0.02 and roughness toward 0.9 by a noise mask thresholded by `Burn`), driven by the same MPC so fire spread is one number; (9) fire spread by parameter: `Spread` 0 to 1 as an emitter user parameter scaling spawn rate and the number of active sources.
- [unverified] Match: a small sprite flame (2 cm, flipbook or a teardrop with panning noise), a 5 cm point light at warm 2000 K, intense for a tiny radius (30 to 60 cm), a thin smoke ribbon after it goes out. Candle: same flame, light flicker by low-pass noise, no sparks. Both are cheap (under 0.1 ms).
- Cost [estimate]: layered sprite fire for a whole house at 400 to 800 live particles is under 1 ms on a 4060; Niagara Fluids grid smoke is much costlier (budget 1 to 3 ms at modest grid sizes) and does not cast Lumen light; prefer sprites for the film, fluids only for one hero plume if time allows.

### Gaps
- No frame-time measurements retrieved for Niagara Fluids or for flipbook fire on any hardware.
- No source for heterogeneous volume smoke (Heterogeneous Volume actors) was retrieved.

---

## 7. Water and weather: rain, wet surfaces, glass, steam, fog

### Takeaway
Wet surfaces are mostly a roughness drop and darkening with a ripple-normal flipbook; running water on glass is a drop mask plus a drop normal feeding refraction only where drops exist.

### Cited Findings
- Common wet approach: make upward-facing surfaces wet by lowering roughness, with ripples from a tileable normal-map flipbook that holds many ripples starting at staggered times — [forum: Rain/Wet shader](https://forums.unrealengine.com/t/rain-wet-shader/16716).
- Ripple tutorial: scale base roughness by about 0.5 and lerp to 0 by the ripple mask; limit ripples to puddle areas painted in vertex colour — [Rainy Surface Shader Part 1: Ripples](https://deepspacebanana.github.io/blog/shader/art/unreal%20engine/Rainy-Surface-Shader-Part-1) (UE4-era).
- A ripple sheet can store a radial gradient in R, X and Y normals in G and B, and a per-ripple time offset in A — [Godot rain puddles reference](https://godotshaders.com/?p=16662) (another engine; the packing idea carries over).
- Rain on glass: black-and-white droplet mask plus droplet normal into refraction; running drops via a flipbook; disable the pane's own refraction and apply it only on drops, masking elsewhere; IOR is the only physical refraction method — [forum: Window Rain Distortion](https://forums.unrealengine.com/questions/217713/window-rain-distortion.html), [forum: strange refraction mapping](https://forums.unrealengine.com/t/strange-refraction-mapping/1327633).
- A screen-space droplet approach computes the normal of an accumulated drop map and offsets screen coordinates — [Godot rain on glass](https://godotshaders.com/shader/rain-on-glass/) (technique reference).
- Decals can darken the colour beneath them — [forum: UE5 decals that darken the colour](https://forums.unrealengine.com/t/ue5-decals-that-darken-the-color-underneath/532094).

### Inferences
- [unverified] Wetness function: `Wet` scalar (0 to 1) from a world-normal-Z mask times a noise puddle mask times a global parameter; base colour multiplied by lerp(1, 0.5 to 0.6, Wet); roughness lerped to 0.05 to 0.15 in puddles, 0.3 to 0.5 elsewhere; add a thin specular via low roughness only, no normal change except ripples in puddles. As a Material Function placed in the master so it applies via a MID parameter, one hour; no per-material rebuild if the generated assets already share a master.
- [unverified] Rain: a GPU emitter in a box that follows the camera (local space, 2000x2000x1500 cm), 1500 to 4000 streak sprites (Velocity Aligned, 1 x 30 cm, alpha 0.05 to 0.2, very bright only when backlit by lamps), spawned on a rate scaled by a user parameter; splashes: spawn on depth-buffer collision death event and play a 4x4 flipbook, 0.2 s; mist under lamps: a large soft additive cone sprite or volumetric fog local density (a `Volumetric fog` height fog plus a few Local Fog Volumes, ~0.2 ms each [estimate]).
- [unverified] Window rain "light function" (planned): use a Light Function material on the window-room light with panning drop masks so the droplets cast moving shadows onto interior surfaces; the pane itself uses the mask and normal for refraction. Light function materials are only evaluated on lights that have them assigned and cost one extra texture sample per pixel lit.
- [unverified] Drips: small stretched sprite with gravity and a 2-frame splash; breath and steam: low-alpha translucent flipbook smoke, spawned on exhale, cold-weather only; steam on the stove already exists.
- [unverified] Fog banks: Exponential Height Fog with Volumetric Fog, Local Fog Volume actors (UE 5.4+ feature) for low banks; cost scales with volumetric fog grid; keep `r.VolumetricFog.GridPixelSize` 8 to 16 and depth distribution 30 to 64 on a 4060 [estimate].

### Gaps
- No Epic page on "the wetness material function" or Local Fog Volumes was retrieved; the names above are from engine knowledge.
- No measured cost for rain on a 4060.

---

## 8. Stylised shading, outlines, post-process materials, film artefacts

### Takeaway
Custom Depth and Custom Stencil plus a post-process material is the documented route for per-object outlines; TSR can make stencil-based passes shimmer, so edge detection should run on a stable input; film artefacts are cheap in a post-process material and two commercial packs show the feature set to imitate.

### Cited Findings
- Outlines by Custom Depth, Custom Stencil and a post-process material (needs the Custom Depth-Stencil Pass set to "Enabled with Stencil") — [300mind guide](https://300mind.studio/blog/outline-effects-in-unreal-engine-5/), [Tom Looman, multi-colour outline](https://tomlooman.com/unreal-engine-outline-multi-color-post-process/).
- Sobel edge detection on the depth buffer for toon lines is a long-standing UE approach; weak on large landscapes — [forum: Sobel edge material](https://forums.unrealengine.com/t/looking-for-a-basic-sobel-edge-post-process-material/566).
- Soft outlines and local mesh outlines without post-processing — [Tom Looman soft outlines](https://tomlooman.com/soft-outlines-in-ue4), [Mesh outlines without post-processing](https://www.tomlooman.com/ue4-local-outlines).
- StencilWorks (third-party) exists to stabilise SceneDepth, CustomDepth and CustomStencil after TSR; it targets jitter under aggressive upscaling — [StencilWorks docs](https://stencilworks.pages.dev/index.print). Not allowed here as a pack; the problem statement is the useful part.
- A blog claims a UE 5.8 change makes toon workarounds unnecessary with a Substrate toon setup; unverified — [Strayspark](https://www.strayspark.studio/blog/substrate-toon-shader-ue5-8-tutorial).
- The Film Emulator product lists halation, grain, gate weave, exposure flicker, gate scratches and film damage in real time; the built-in grain setting failed for one 5.4.4 user while post-process materials worked — [Fab listing](https://www.fab.com/listings/a1b71c8a-82f3-4846-be62-bc091f91db84), [forum: film grain not working 5.4.4](https://forums.unrealengine.com/t/film-grain-post-process-not-working-in-ue5-4-4/2013141). A tool-kit adds dust, dirt, scratches and texture-based grain — [Imperfecter thread](https://forums.unrealengine.com/t/hubert-mika-imperfecter-post-process-toolkit/2421274). A VHS-style post-process material tutorial exists — [80.lv](https://80.lv/articles/learn-how-to-create-vhs-like-post-process-material-in-ue5). Film and VHS filter materials with scratches as a material function — [polycount](https://polycount.com/discussion/231091/documentation-film-vhs-filters-for-unreal-engine).
- Post-process materials need the Unlit shading model and SceneTexture access; PostProcessInput0 is the safe colour read — [Post Process Materials](https://dev.epicgames.com/documentation/unreal-engine/post-process-materials-in-unreal-engine?lang=ko).

### Inferences
- The project's characters already have an ink outline; if it is inverted-hull it is TSR-stable by construction because it is geometry; if it is post-process, detect edges from Custom Stencil IDs (integers, no jitter in the ID itself) and avoid depth-difference thresholds at TSR's reduced resolution; use `r.TSR` or DLSS with an "After Tonemapping" blendable if lines shimmer [unverified]. Line boil is avoided by not animating the line width noise per frame, or by changing it only at 12 Hz.
- [unverified] Selective colour for the black and white hall: a post-process material converting scene colour to luminance (dot with (0.299, 0.587, 0.114)), then lerp back toward colour by a mask: either a Custom Stencil ID on blood decals/particles (decals need `Render CustomDepth Pass` in the decal actor) or a hue test, `saturate((R - max(G,B)) * k)` so only strongly red pixels keep colour; stencil is more reliable. One pass, under 0.2 ms [estimate]. Place it in the Before Tonemapping location so exposure and film curve still apply.
- [unverified] Film artefacts recipe (one post-process material, all parameters from an MPC): grain = blue-noise or hashed noise texture offset by frame index at 24 Hz, amplitude luminance-weighted (more in shadows), 0.02 to 0.06 of range; gate weave = UV offset of up to ±0.0015 screen at 1 to 3 Hz plus a rare 0.004 jump; flicker = exposure multiplier 1 ± 0.03 at 8 to 12 Hz; scratches = 1 to 3 vertical thin lines, random x, 1 to 3 frames life, only 20 percent of frames; dust = a tiled dust-texture sampled at random offsets and held for 2 frames; light leak = a slow warm gradient from a screen edge, rarely, additive; reel-change cue marks = a small circle in the top-right corner for 6 frames (cue dot) twice per scene; splice jump = a 2-frame duplication of the previous frame via a held time parameter (needs a scene history or a cut on the sequencer, so use black frame plus offset instead); leader = a countdown card rendered as UI; work-print look = slight desaturation, higher contrast, and a burned-in timecode text. Total cost about 0.1 to 0.3 ms [estimate]. Keep amplitude low so it reads on a 1080p video compressed for upload.
- [unverified] Hatching or halftone: screen-space halftone from a rotated dot grid thresholded by luminance (blend after tonemap, subtle); posterised light: quantise the luminance with `floor(L * n) / n` smoothed by a small ramp; rim light in material: Fresnel exponent 3 to 5 multiplied by a light-direction dot and emissive at film-exposure values (10 to 40).

### Gaps
- Substrate toon claims and any UE 5.8 or 5.9 stylisation changes: not verified (single blog).
- No source retrieved for whether the project's DLSS path interacts with stencil outlines.

---

## 9. Blood for a Teen rating and selective colour

### Takeaway
No retrieved sources address blood; the guidance is general craft and should be treated as estimates. The project's own rule (brief, leaves nothing behind) is compatible with small particles and a fast-fading decal.

### Cited Findings
- Decals that darken what is beneath them are possible in UE5 (relevant to a blood mark); no rating-specific guidance found — [forum: UE5 decals that darken the colour](https://forums.unrealengine.com/t/ue5-decals-that-darken-the-color-underneath/532094).

### Inferences
- [unverified] Stylised brief blood: a 6 to 10 frame spray of 10 to 20 small stretched sprites with gravity, a single flat dark red (not glossy, not wet-looking), a 0.5 s fade decal with a dithered or noise-eaten edge so it dissolves instead of cutting, no persistent pooling, no wounds or exposed anatomy, no blood in the court or on characters beyond a fading tint. For the black-and-white hall use the selective colour pass in section 8 with a stencil ID on blood particles and decals so only blood is red. Camera-away or off-axis hits and a white flash frame are the cheap ways to imply rather than show.

### Gaps
- ESRB descriptors for Teen were not looked up in this run; the project's CLAUDE.md already states the rule ("killing is implied, never shown; blood is brief and leaves nothing behind").

---

## 10. Materials that lift generated assets (detail, wear, de-lighting, skin, cloth, eyes, glass)

### Takeaway
Little primary documentation was retrievable on these; Substrate is production-ready in 5.7 but must be explicitly enabled in upgraded projects, and its performance cost is unmeasured in the sources.

### Cited Findings
- Substrate is described as production-ready and enabled by default as of UE 5.7 in Epic's release notes; existing projects updated to 5.7 or later keep the non-Substrate path unless Substrate is enabled in project settings; Epic advises verifying performance and scalability; documentation lists many features as Beta or Experimental — [UE 5.7 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-7-release-notes), [Overview of Substrate Materials](https://dev.epicgames.com/documentation/unreal-engine/overview-of-substrate-materials-in-unreal-engine?lang=de), [UE 5.7 launch post](https://unrealengine.com/en-US/news/unreal-engine-5-7-is-now-available), [DigitalProduction coverage](https://digitalproduction.com/2025/11/12/unreal-engine-5-7-foliage-pcg-and-in-editor-ai/) (the "Beta or Experimental" caution comes from a commentary piece, not from the notes).
- Substrate supports layered materials such as metal, clear coat, skin and cloth — [forum: UE5 Substrate material system](https://forums.unrealengine.com/t/ue5-substrate-material-system/2653608).
- Substrate with alpha output plus IOR refraction wrote alpha 1.0 in scene capture in a 5.8.1 report — [thread](https://forums.unrealengine.com/t/ue-5-8-1-d3d12-rough-refraction-destroys-the-scene-capture-alpha-channel/2753870).
- A Substrate toon-shader tutorial for UE 5.8 exists; unverified — [Strayspark](https://www.strayspark.studio/blog/substrate-toon-shader-ue5-8-tutorial).

### Inferences
- Does Substrate help here? Probably not worth switching on the last day: changing the shading path alters every material in a generated level and risks the package (the project notes say the preview-engine package has failed before). Its gains (fuzz, subsurface, clear coat) can be approximated in the default model: Cloth shading model (fuzz colour, cloth), Subsurface Profile for skin, Clear Coat model for lacquer [unverified, standard shading models]. Decision belongs to the human and the driver; recommend no.
- [unverified] Lift recipe for generated meshes in a master material, in order of payoff per hour: (1) a world-aligned tiling detail normal (triplanar via `WorldAlignedTexture` function) blended at 0.3 to 0.5 strength at two scales to break up smooth AI textures; (2) macro variation: a low-frequency noise (or a 256 px grey texture sampled at 1/10 scale) multiplied into albedo by ±10 percent and into roughness by ±15 percent; (3) a roughness floor and ceiling (clamp 0.25 to 0.85) so generated textures that bake roughness inconsistently look consistent; (4) flatten baked-in lighting: remap albedo luminance toward a mean with `lerp(color, mean, 0.3)` or a high-pass (divide by a heavily blurred mip, `TextureSample` at high mip bias) to remove baked shadows; (5) edge wear and dirt without vertex colours: a curvature approximation from `ddx/ddy` of the world normal (`length(ddx(N)) + length(ddy(N))`), or an AO-style mask from the SDF (`DistanceToNearestSurface` with Distance Field AO on), multiplied by a noise to wear edges lighter and crevices darker; (6) seam fixes: for visible UV seams on generated textures, triplanar projection of the same texture hides them at the cost of three samples; (7) subsurface for skin: Subsurface Profile asset with a low radius, or Two-Sided Foliage-like cheap subsurface using `SubsurfaceColor`; (8) cloth: Cloth shading model with `Fuzz Color` slightly lighter than albedo, plus a sheen via a Fresnel term; (9) hair: cards with alpha-to-coverage dithered masked blend and a Kajiya-Kay style anisotropic highlight [verify in 5.9], or the generator's shell hair with a rim; (10) emissive eyes: an emissive scalar parameter multiplied by a high value (20 to 60 at this exposure), driven by a Material Parameter Collection or per-character MID for the tell flare; (11) night windows: a Material Function `FakeInterior` (parallax cubemap of a room, interior-mapping by ray-plane intersection in tangent space) with an emissive mask for lit windows, one in three lit, flicker for a TV; (12) neon: emissive 30 to 80 with a tube mesh plus a faint additive bloom sprite; bloom does the rest [estimate].
- Costs [estimate]: each of these adds a few texture samples and ALU, well under 0.1 ms per fullscreen coverage on a 4060; triplanar ×3 samples; the material instruction count matters more than any single feature.

### Gaps
- No primary source retrieved for any of the recipes above except the Substrate status lines. Names such as `WorldAlignedTexture`, Subsurface Profile and Cloth shading model are standard UE features from general knowledge, not cited.
- No independent Substrate performance figures were found.

---

## 11. Destruction and reaction (Chaos, physics props, swap meshes, glass, cloth, paper)

### Takeaway
I found no sources in this run for destruction, glass breaking, cloth or paper; all of the following is unverified craft advice.

### Cited Findings
- None retrieved.

### Inferences
- [unverified] Cheapest first: swap mesh (intact mesh replaced by a pre-fractured two- or three-piece version when hit, pieces simulated as simple physics bodies for 2 s then faded by a scalar and destroyed), 30 minutes per prop type; simple physics props (a lamp as a physics constraint with angular damping, impulse on hit), 20 minutes; Chaos geometry collections are the heaviest to author and to package, only justified for one hero glass pane. Glass breaking: swap to a shard mesh set with Niagara mesh particles (30 to 60 shards, gravity, collision, 1.5 s life, fade) plus a sound; dust puff: a short sprite burst at impact; paper flying: a small Niagara emitter with plane mesh particles, curl noise and rotation; curtains: vertex-animation material (sine sway masked by height, a user parameter for strength set by gameplay when a shot passes) is far cheaper and safer than cloth in a package; Chaos cloth only if a close-up needs it.

### Gaps
- No source on Chaos destruction state in 5.7 to 5.9 (Chaos Destruction is being reworked in recent versions per engine knowledge, unverified).
- Nothing on packaged-build failures with geometry collections.

---

## 12. Optimisation (overdraw, translucency, particle budgets on a 4060)

### Takeaway
Epic's render-module reference itself advises few and small particle lights; beyond that this run retrieved no measured budgets, so the numbers below are estimates.

### Cited Findings
- Particle lights should be few; cost rises with size and count — [Niagara render module reference](https://dev.epicgames.com/documentation/unreal-engine/render-module-reference-for-niagara-effects-in-unreal-engine).
- `stat NiagaraStateless` gives a combined cost for lightweight emitters (5.6.1) — [forum](https://forums.unrealengine.com/t/niagara-debugger-lightweight-stateless-emitters/2733793).
- Lightweight emitters are the lowest-cost option for fixed-function effects — [Lightweight emitters overview](https://dev.epicgames.com/documentation/unreal-engine/niagara-lightweight-emitters-overview).
- Niagara mesh particles can cost GPUSceneUpdate time — [forum](https://forums.unrealengine.com/t/high-cost-of-gpusceneupdate-due-to-niagara-meshes/2656245).
- GPU ray-traced collisions need hardware RT and DX12 and are experimental — [Epic doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/gpu-raytracing-collisions-in-niagara-for-unreal-engine).

### Inferences
- [unverified] Tools: `stat Niagara`, `stat NiagaraOverview`, `fx.Niagara.Debug.*`, the Niagara Debugger (Window, Developer Tools), viewmode `Shader Complexity` and `Quad Overdraw` (the Optimization Viewmodes menu), `ProfileGPU` and `stat GPU`. Rules of thumb [estimate]: additive overdraw is the main cost; keep sprite sizes under about a quarter of the screen, use tight-fitting cards (trim transparent corners; Sprite renderer "Cut Out" geometry, `Particle Cutout` setting with a texture alpha cutout) to cut fill; half-resolution translucency (`r.SeparateTranslucencyScreenPercentage 50`) for smoke and fire, at the price of blocky edges, with the outline and eyes kept out of it; translucency lighting mode `Surface ForwardShading` or `Volumetric NonDirectional` for smoke instead of `PerPixel` volumetric directional; target under about 2 ms of total FX on a 4060 at 1080p (about 12 percent of a 60 fps frame) with DLSS in use.
- Check effects in the packaged build, since the project notes say the package can differ from the editor (CLAUDE.md).

### Gaps
- No measured budgets retrieved; every number is an estimate.
- No source on effect-type significance behaviour in 5.9.

---

# Pass 2 (read from the installed engine, C:\Program Files\Epic Games\UE_5.9, read-only; items below are engine-verified unless marked otherwise)

Where Pass 1 said "[unverified]" and a Pass 2 line verifies or corrects it, the Pass 2 line wins. The Niagara light renderer is covered in lighting_rendering.md (P2.1) and is not repeated here.

## P2.A What the project's `call(...)` authoring layer is, and what it cannot do

### Takeaway
The calls in make_fx.py (`AddModule`, `SetStackInputData`, `SetRendererData`, `AddRenderer`, `GetStackIssues`, `ApplyStackIssueFix`) are the engine's own Experimental plugin NiagaraToolsets, not Python. It can add and remove emitters, modules, renderers and user variables and write module inputs. It has no function to create a new module script or Scratch Pad.

### Engine-verified findings
- File: `Engine/Plugins/Experimental/Toolsets/NiagaraToolsets/Source/NiagaraToolsets/Private/NiagaraToolset_System.h`. Readers: GetSystemSchema, GetEmitterSchema, GetRendererSchema(RendererClass), GetDataInterfaceSchema, GetStackInputSchema, GetModuleSchema(+FromAsset), GetDynamicInputSchema, GetSystemSummary, GetEmitterSummary, GetEmitterTopology, GetScriptStackTopology, GetModuleTopology, GetStackInputTopology, GetUserVariables, GetSystemData, GetEmitterData, GetRendererData, GetStackInputData, GetEmitterInputValues, GetModuleInputValues, GetDynamicInputChain, GetSystemDependencies, GetAvailableDynamicInputs(Type). Writers: CreateNiagaraSystem(Name, Path, TemplateSystem), SetSystemData, SetEmitterData, SetRendererData, AddUserVariables, RemoveUserVariables, AddEmitter(System, TemplateEmitter, Name), RemoveEmitter, AddRenderer(location, RendererClass), RemoveRenderer, AddModule(location, ModuleAsset), RemoveModule, SetModuleEnabled, AddSetParametersModule(location, entries), AddSetParameterEntry, RemoveSetParameterEntry, SetStackInputData. Async: GetSystemCompileState, GetStackIssues, ApplyStackIssueFix.
- `NiagaraToolset_Assets.h`: GetAssetDiscoveryInfo, FindNiagaraScripts, GetNiagaraScriptDigest(path), SetNiagaraScriptDescription. `NiagaraToolset_Component.h`: SetSystem, GetUserVariables, SetVariable, GetVariable.
- The NiagaraEditor module itself exposes almost nothing to Python (BlueprintCallable only in NiagaraBakerFunctionLibrary.h, UpgradeNiagaraScriptResults.h, NiagaraExternalSystemEditorUtilities.h).

### Inferences
- To write attributes no stock module writes (for example `Particles.LightRadius`), use AddSetParametersModule with that attribute as an entry. New logic beyond stock modules has to go through HLSL strings in stock inputs (the project already does, make_fx.py line 190) or dynamic inputs.
- Work-around pattern: one template system with `User.*` variables (already used: `User.Count`, `User.Speed`), variants set from C++ with SetVariable*.

### Gaps
- Module input names live inside binary .uasset files and could not be listed (no `strings` tool available). Only names the project already uses are confirmed.

## P2.B Real Niagara module names in 5.9 (asset names under `Engine/Plugins/FX/Niagara/Content`)

### Engine-verified findings
- Modules/Emitter: EmitterBounds, EmitterLifeCycle, EmitterState, SpawnBurst_Instantaneous, SpawnByTrigger, SpawnParticlesFromSimCache, SpawnPerFrame, SpawnPerUnit, SpawnRate. Modules/System: CompleteIfUnused, SystemLifeCycle, SystemState. Modules/Scalability: EmitterScalability, NumInstancesCull, SystemScalability.
- Spawn/Location: BoxLocation, ConeLocation, CurlNoiseLocation, CylinderLocation, GridLocation, RotateAroundPoint, SkeletalMeshLocation, SkeletalMeshSkeletonLocation, SkeletalMeshSurfaceLocation, SocketLocation, SphereLocation, SpawnParticlesInGrid, StaticMeshLocation, SystemLocation, TorusLocation. Spawn/Velocity: AddVelocity, AddVelocityFromPoint, AddVelocityInCone, LinearForce, PointForce, ScaleVelocity, StaticMeshVelocity. Spawn/Decal: InitialDecalOrientation.
- Update/Forces: AccelerationForce, AerodynamicDrag, CurlNoiseForce, Drag, DragForce, GravityForce, LimitForce, LineAttractionForce, PointAttractionForce, SpringForce, VectorNoiseForce, VortexForce, WindForce. Update/Color: Color, ScaleColor, ScaleColorBySpeed, ScaleColorByVelocity. Update/Size: ScaleSpriteSize, ScaleSpriteSizeBySpeed, SpriteSizeScale, ScaleMeshSize, MeshSizeScale. Update/SubUV: SubUVAnimation (plus V2). Update/Orientation: MeshLookAt, MeshRotationForce, MeshRotationRate, OrientMeshToVector, SpriteRotationRate, GenerateTorque. Update/Lifetime: KillParticles, KillParticlesInVolume, ParticleState, UpdateAge. Update/Camera: CameraOffset, MaintainInCameraParticleScale, ScaleAttributesByCameraDistance, ViewMask, ViewRecycler. Update/Material: DynamicMatParams (0 to 3), DynamicMaterialParameters, ParticleColorParams. Update/Utility: CurlNoise, DoOnce, FrameCounter, IncrementOverTime, InterpolateOverTime, LerpParticleAttributes, QueryGBuffer, SampleGBuffer, TemporalLerp, Timeline, VectorNoiseValue, DebugDraw, AsyncGPUTrace.
- Modules/Collision: Collision, CollisionQuery, CollisionQueryAndResponse, CollisionLinearImpulse, CollisionRest, AnalyticalCollisionQuery, NiagaraDistanceFieldCollisions, RayTrace, SceneDepthTest, AlignParticlesWithCollisionPlane, PBD_IntraParticleCollision, DebugCollisionEvents, neighbour-grid helpers. Modules/Events: GenerateCollisionEvent, GenerateDeathEvent, GenerateLocationEvent, ReceiveCollisionEvent, ReceiveDeathEvent, ReceiveLocationEvent. Modules/Ribbons: RibbonWidth, RibbonWidthScale, ScaleRibbonWidth, FN_InitializeRibbonAttributes. Modules/Beams: BeamEmitterSetup, BeamWidth, SpawnBeam, UpdateBeam. Modules/Light: Light_Attributes. Modules/Decal: Decal_Attributes. Modules/Audio: PlayAudio, PlayLoopingAudio, PlayPersistentAudio, UpdatePersistentAudio, InitializeAudioPlayer. Modules/RVT: SampleRuntimeVirtualTexture. Modules/Landscape: SampleLandscape.
- DefaultAssets/Templates/Emitters: BlowingParticles, ConfettiBurst, DirectionalBurst, DynamicBeam, Fountain, HangingParticulates, LocationBasedRibbon, Minimal, OmnidirectionalBurst, RecycleParticlesInView, SimpleSpriteBurst, SingleLoopingParticle, StaticBeam, UpwardMeshBurst. Templates/Systems: AttributeReaderTrails, DirectionalBurst, DirectionalBurstLightweight, FountainLightweight, MinimalLightweight, RadialBurst, SimpleExplosion.
- NiagaraFluids/Content/Templates: Gas (2D, 3D), Liquid (2D, 3D), Sand, SourceParticles, Utility (Grid2D, Grid3D, Particles, ShallowWater). Plugins present: NiagaraNanite, NiagaraSimCaching, NiagaraMRQ, NiagaraUIRenderer, NiagaraInsights, CascadeToNiagaraConverter.

### Inferences
- `SpawnPerUnit` is the exact name for distance-based ribbon spawning (Pass 1 said "Spawn Per Unit": right). `ScaleColor` with HLSL in `Scale RGB` (make_fx.py line 190) is the right place for exposure-matched colour ramps.

### Gaps
- NiagaraNanite's function was not read.

## P2.C Renderer properties from the 5.9 headers

### Engine-verified findings
- Ribbon (`NiagaraRibbonRendererProperties.h`): FacingMode (Screen default, Custom), DrawDirection, Shape (Plane, MultiPlane, Tube, Custom), WidthSegmentationCount 1 to 16, TessellationMode (Automatic, Custom, Disabled), CurveTension 0 to 0.99, TessellationFactor ("Max Tessellation Factor") 1 to 16, TessellationAngle 0 to 180 (0 = use the maximum), MaxNumRibbons. Per-UV-channel settings (UV0Settings, UV1Settings, struct FNiagaraRibbonUVSettings): DistributionMode = "Uniform Scale (By Segment)", "Non-Uniform Scale (By Total Length)", "Tiled (By Segment Length)", "Tiled By Distance (By Particles.RibbonUVDistance)" (the last needs the RibbonUVDistance attribute; train-track UVs); LeadingEdgeMode and TrailingEdgeMode = SmoothTransition (UVs may leave 0 to 1; use clamped textures) or Locked (0 at the leading edge, 1 at the trailing edge); TilingLength, Offset, Scale; age offset mode Scale (scrolls with age, rescales to the live age range) or Clip (uses normalised age directly, clips). Old per-UV fields are `_DEPRECATED`: the Pass 1 name "UV0AgeOffsetMode" now lives inside the UV settings struct. Bindings: Position, Color, Velocity, NormalizedAge, RibbonTwist, RibbonWidth, RibbonFacing, RibbonId, RibbonLinkOrder, MaterialRandom, DynamicMaterial 0 to 3, RibbonUVDistance, U0/V0/U1/V1 overrides, Prev* (motion vectors).
- Sprite (`NiagaraSpriteRendererProperties.h`): Alignment, FacingMode, SortMode (None default), SubImageSize, bSubImageBlend, PivotInUVSpace, bEnableCameraDistanceCulling with MinCameraDistance and MaxCameraDistance (default 1000 cm, culling only when enabled), Min/MaxFacingCameraBlendDistance, bCastShadows (default true), PixelCoverageMode (Automatic) and PixelCoverageBlend (1.0), CutoutMode (None default) with CutoutTexture, BoundingMode (vertex count), AlphaThreshold, OpacitySourceMode, GpuTranslucentLatency, MacroUVRadius, RendererVisibility. Bindings: Position, Color, Velocity, SpriteRotation, SpriteSize, SpriteFacing, SpriteAlignment, SubImageIndex, DynamicMaterial 0 to 3, CameraOffset, UVScale, PivotOffset, MaterialRandom, CustomSorting, NormalizedAge.
- Base class: `bAllowInCullProxies` (default true), `RendererEnabledBinding`.
- Light renderer: `IsSimTargetSupported` is true for CPU sims, and for GPU sims only when SourceMode is Emitter (one light per emitter). So "CPU only" is true for particle-source mode only.

### Inferences
- Sprite CutoutMode (a tight polygon around the visible part of each flipbook frame, from CutoutTexture or the material's opacity) is the engine's own overdraw reducer for additive sprites; try it first on fire and smoke flipbooks (minutes of work).
- The project's blade trail (make_fx.py lines 425 to 446) sets only Material and bCastShadows on its ribbon: tessellation, UV distribution and edge modes stay at defaults, so tessellation settings and UV modes are open improvements.

### Gaps
- Mesh renderer header not read this pass; defaults of ribbon UV settings not read.

## P2.D Component API, pooling, time dilation, effect types

### Engine-verified findings
- `UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContext, System, Location, Rotation, Scale, bAutoDestroy=true, bAutoActivate=true, PoolingMethod=ENCPoolMethod::None, bPreCullCheck=true)`; SpawnSystemAttached has the same tail; `...WithParams(FFXSystemSpawnParameters)` variants exist.
- `ENCPoolMethod`: None; AutoRelease (fire and forget; touching it after its first tick is unsafe); ManualRelease (caller must release to pool or it leaks; for persistent FX whose parameters change).
- `UNiagaraComponent`: SetForceSolo; SetCustomTimeDilation(float) with the header note "only available on components that are in solo mode currently"; SetAgeUpdateMode (ENiagaraAgeUpdateMode: TickDeltaTime, DesiredAge, DesiredAgeNoSeek), SetDesiredAge, SetSeekDelta, SetMaxSimTime, SetCanRenderWhileSeeking, SetAutoDestroy, SetTickBehavior (UsePrereqs, UseComponentTickGroup, ForceTickFirst, ForceTickLast), SetRandomSeedOffset, AdvanceSimulation(TickCount, TickDeltaSeconds), SetAllowScalability, WarmupTickDelta.
- `UNiagaraEffectType` (`Classes/NiagaraEffectType.h`): per-platform bCullByDistance and MaxDistance; bCullMaxInstanceCount and MaxInstances; bCullPerSystemMaxInstanceCount and MaxSystemInstances; bCullWhenNotRendered and MaxTimeWithoutRender; bCullByViewFrustum, bAllowPreCullingByViewFrustum, MaxTimeOutsideViewFrustum; global-budget culling (bCullByGlobalBudget, MaxGlobalBudgetUsage and scaling ramps).

### Inferences
- Slow-motion-safe effect: spawn solo (SetForceSolo true) and set SetCustomTimeDilation to the effect's own rate, or use DesiredAge mode driven from a real-time clock you own. Whether global time dilation also scales a non-solo component is not stated in the headers read: test once.
- AutoRelease for sparks, hits and flashes; ManualRelease for the blade trail (its user variables change per blow).

### Gaps
- bPreCullCheck consequences (a spawn skipped when out of view) not read in detail.

## P2.E Post-process locations, scene textures, material nodes, shading models, toon

### Engine-verified findings
- `EBlendableLocation` (`Engine/Classes/Engine/BlendableInterface.h`): BL_SceneColorBeforeDOF (rendering resolution, linear, Input0 scene colour without AfterDOF translucency, Input1 AfterDOF translucency); BL_SceneColorAfterDOF (rendering resolution); BL_TranslucencyAfterDOF (modifies that translucency before composition); BL_SSRInput (display resolution with TSR/TAAU, Input0 = TAA/TSR output, composes a backplate into SSR); BL_SceneColorBeforeBloom (display resolution with TSR/TAAU, linear); BL_ReplacingTonemapper (display resolution, linear inputs); BL_SceneColorAfterTonemapping (display resolution; inputs and outputs in the display colour space). 5.4 renamed BL_BeforeTranslucency to BeforeDOF, BL_BeforeTonemapping to AfterDOF, BL_AfterTonemapping to AfterTonemapping.
- Scene texture ids (`MaterialSceneTextureId.h`): BaseColor, Specular, Metallic, WorldNormal, SeparateTranslucency, Opacity, Roughness, MaterialAO, CustomDepth, PostProcessInput0 to 6, DecalMask, ShadingModelColor, ShadingModelID, AmbientOcclusion, CustomStencil, StoredBaseColor, StoredSpecular, Velocity, WorldTangent, Anisotropy, IsFirstPerson, ToonShadingId, UserSceneTexture0 to 6. `MaterialExpressionUserSceneTexture` reads a named screen texture written by an earlier post-process pass (options Filtered, Clamped), so post passes can chain.
- Material expression classes (Engine/Public/Materials): SceneTexture, SceneDepth, SceneColor, SceneTexelSize, ScreenPosition, ViewSize, UserSceneTexture, DepthFade, DistanceFieldApproxAO, DistanceFieldGradient, DistanceToNearestSurface, PixelNormalWS, WorldPosition, ObjectPositionWS, PerInstanceCustomData, VertexColor, VertexInterpolator, DDX, DDY, Fresnel, BumpOffset, Noise (ENoiseFunction; Simplex Texture-based is about 77 instructions per level with 4 texture lookups and cannot tile), VectorNoise, Sobol, TemporalSobol, ColorRamp, CurveAtlasRowParameter, Custom, CollectionParameter, DynamicParameter, ParticleColor, ParticleRelativeTime, ParticleMacroUV, ParticleSubUV, ParticleSpeed, ParticleRandom, SphericalParticleOpacity, Desaturation, RgbToHsv, HsvToRgb, BlackBody, EyeAdaptation, EyeAdaptationInverse, DecalColor, DecalLifetimeOpacity, DBufferTexture, RuntimeVirtualTextureSample, SphereMask, SmoothStep, Panner, Rotator, RotateAboutAxis, LightVector, MainDirectionalLight, ReflectionVectorWS, Substrate node family, SingleLayerWaterMaterialOutput, ThinTranslucentMaterialOutput, MotionVectorWorldOffsetOutput, SamplePhysicsField, NeuralPostProcessNode, MaterialFunctionCall, MaterialAttributeLayers.
- `MaterialEditingLibrary.h` (Editor/MaterialEditor): CreateMaterialExpression(Material, Class, X, Y), CreateMaterialExpressionInFunction, DuplicateMaterialExpression, Delete*, ConnectMaterialProperty(from, outputName, property), ConnectMaterialExpressions(from, outputName, to, inputName), Disconnect*, RecompileMaterial (returns error strings), GetMaterialErrorExpressions, LayoutMaterialExpressions, GetMaterialExpressionInputNames/OutputNames/InputTypes, SetMaterialUsage, UpdateMaterialFunction, SetMaterialInstanceParent, ClearAllMaterialInstanceParameters, and Set/Get MaterialInstance Scalar, Vector, Texture, StaticSwitch, RuntimeVirtualTexture, SparseVolumeTexture and ToonProfile parameter values (with parameter Association, so layer parameters are settable).
- Shading models: Unlit, DefaultLit, Subsurface, PreintegratedSkin, ClearCoat, SubsurfaceProfile, TwoSidedFoliage, Hair, Cloth, Eye, SingleLayerWater, ThinTranslucent, Substrate (hidden), FromMaterialExpression.
- Translucency lighting modes (header comments): VolumetricNonDirectional (cheapest per pixel, ignores the normal, for smoke and dust), VolumetricDirectional (needs bGenerateSphericalParticleNormals for a useful tangent space), PerVertex variants (lighting per vertex, "significantly less" pixel cost, directional lights unshadowed in the distance), Surface (volume-accumulated, blurry, limited distance, diffuse only; for glass and water).
- Toon in 5.9: a Substrate Toon BSDF and `UToonProfile` (`Engine/Classes/Engine/ToonProfile.h`, up to 256 profiles) with a diffuse ramp, a specular ramp (each with a ramp-offset texture, a distance field recommended, strength and size), shadow hatching (`ShadowHatchingPatternTexture` whose R, G, B, A channels go from light to bold hatching as the shadow darkens, a distribution curve, size, strength, `ShadowExtinctionCoefficient`) and indirect-light scales and reflection textures. A variable `r.Substrate.Experimental.ToonUnifiedDiffuse` exists, so Toon is probably still experimental. No outline code was found in the renderer or shaders (grep for "ToonOutline" found nothing): the Pass 1 blog claim that 5.8 removes the need for outline workarounds is not supported by the installed 5.9 engine. `PPI_ToonShadingId` lets a post-process mask by toon-shaded surface.

### Inferences
- Toon ramps and shadow hatching need Substrate enabled project-wide (a large change); the cheap hatch and posterise route is a post-process material using the `Posterize` function and `Noise` or a generated pattern.
- Outline or selective-colour passes at BeforeDOF or AfterDOF run at rendering resolution, before upscaling (stable, softer); at BeforeBloom or later they run at display resolution after the upscaler (crisper, no temporal accumulation, may shimmer). Grain and gate weave belong at AfterTonemapping so the upscaler does not smear them.

### Gaps
- Substrate enablement cost on the 4060 with these materials: not measured.

## P2.F Ready-made engine material functions (assets under `Engine/Content/Functions`)

### Engine-verified findings
- Texturing: WorldAlignedTexture (+_MipBias, _SeperateChannels, _Complex), WorldAlignedNormal, HighQualityWorldAlignedNormals, TriplanarCameraVector, LocalAlignedTexture, SlopeMask, WorldAlignedBlend, TextureVariation (+_RotateUV, _RotateNormals), Texture_Bombing, DetailTexturing, ParallaxOcclusionMapping, BumpOffset, Flowmaps (2D, 3D), TangentSpaceFlow, WorldSpaceFlow, FlipBook, FlipBook_MotionVectors, FlipBook_UniformNonUniform, SubUV_Function, HeightLerp, TwoSidedTexturing, CustomRotator, FlattenNormal, PackedDistanceField.
- Shading: FuzzyShading, Fresnel, AxisAlignedFresnel, MetallicShading, PowerToRoughness, GGXSpecular, Sphere_AO.
- Image and screen: Posterize, HighPassFunction, HighPassTexture, UnSharpMask, ColorCorrection, CheapContrast, SCurve, HueShift, SceneTextureAverage, SpiralBlur-SceneTexture, AbberatedBlur-Texture, MotionBlur-Texture, DitherTemporalAA, ScreenResolution, SampleSceneDepth, ScreenAlignedUVs, StencilMaskCompare, DepthFromWorldPosition.
- Procedurals: NormalFromHeightmap, NormalFromFunction, HeightToNormalSmooth, PerturbNormalHQ and LQ, GeneratedBand, curl and gradient from 3D derivatives; gradients: BellCurve, BoxMask-2D/3D, RadialGradient, SphereGradient, LinearGradient, GeneratedRoundRect.
- Particles: ParticleDOF, Distance_Blend, RandomUVs, ParticleSizeByPixelUnits, 3dParticleOpacity, MacroUVs. Opacity and volume: SoftOpacity, CameraDepthFade, BeersLaw, Henyey-Greenstein-Phase, SchlickPhase, ExponentialDensity, RayMarchHeightMap.
- Windows and glass: **InteriorCubemap** (Cubemaps folder), Refract, DistanceLimitedReflections, ViewAlignedReflection. Wear: Lerp_ScratchGrime, Lerp_ScratchGrime2, ScratchGrime_Blend; layers: MatLayerBlend_StandardWithMaskEdgeTint, MatLayerBlend_BlendAngleCorrectedNormals; BlendAngleCorrectedNormals.
- Wind and WPO: SimpleGrassWind, SplineThicken, PivotPainter 1 and 2, Motion_4WayChaos.
- Math: RemapValueRange, WrapFloat, WithinRange, SmoothThreshold, ValueStep, RandomPannerTime, SteppingPannerTime.

### Inferences
- Pass 1's world-aligned, posterize and interior-mapping recipes are now backed by shipped functions: no HLSL needed. Searching function names for wet, rain, ripple, grain, halftone, hatch and outline found nothing: those must be built from nodes (Pass 1 recipes stand, flagged "to build").

### Gaps
- Function pin names are inside binary assets and were not read.

## P2.G How bright emissive must be at the project's exposure, and when bloom appears (from the engine's exposure and bloom code)

### Takeaway
At the project's setting (min and max auto-exposure brightness both 5.0 with `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True`, make_fx/make_sets.py lines 1788-1789 and DefaultEngine.ini line 7), the exposure is EV100 5 and a scene value of 32 maps to display-linear 1.0 (white point), 5.76 maps to mid grey 0.18. So "mid grey of 5" in the project's words is right (5.76). Pure white needs 32; anything above 32 is over-white and feeds bloom hard.

### Engine-verified findings
- `PostProcessEyeAdaptation.cpp`: with Extend Default Luminance Range on, `MinWhitePointLuminance = EV100ToLuminance(LuminanceMax, AutoExposureMinBrightness)` (lines 659-663); `EV100ToLuminance(LuminanceMax, EV100) = LuminanceMax * 2^EV100` (`RenderCore/Public/RenderUtils.h`); `LuminanceMax = 0.78 / r.EyeAdaptation.LensAttenuation` with the CVar default 0.78, so LuminanceMax = 1 (lines 377-390, CVar at line 108). EV100 5 gives white point luminance 32. `MinAverageLuminance = WhitePoint * 0.18` (line 715), so average luminance 5.76.
- `PostProcessEyeAdaptation.usf` `EyeAdaptationCommon` (lines 168-198): `TargetExposure = TargetAverageLuminance / 0.18` (= 32), `ExposureScale = Compensation / TargetExposure`; the compensation is 2^AutoExposureBias (`GetAutoExposureCompensationFromSettings`, default bias 0 so 1). Hence the exposed value = scene value / 32. The project sets no exposure bias (grep found none).
- Exposed-value table (scene value, exposed linear = scene/32, before the tonemapper): 5.76 -> 0.18 (mid grey); 22 (a lit window per docs/FACTS.md line 113) -> 0.69; 20 (flame) -> 0.63; 32 -> 1.0 (white point); 60 (spark flash in make_fx.py lines 229, 413) -> 1.9; 90 (hottest spark streak, line 211) -> 2.8. Treat these as pre-tonemap numbers; the tonemapper curve compresses highlights, so 1.0 exposed is bright but not clipped.
- Bloom (`PostProcessBloom.usf` lines 56-66, `Scene.cpp` lines 454-466): with `BloomThreshold = -1` (the default; the project does not override it) every pixel feeds bloom in proportion (`BloomAmount = 1`), so a source's halo scales linearly with its exposed value. With a threshold of 0 or higher the amount is `saturate((exposedLuminance - threshold) * 0.5)`: threshold 1 gives no bloom below exposed 1 (scene 32) and full bloom from exposed 3 (scene 96). Default gaussian-sum-of-Gaussians tints: 0.3465, 0.138, 0.1176, 0.066, 0.066 (sizes 0.3, 1, 2, 10, 30), `BloomIntensity` default 0.675 (project 0.85, make_sets.py line 1795), `BloomSizeScale` 4. Total bloom weight is about 0.734 x intensity, so at 0.85 about 62 percent of a source's energy is spread into halos.

### Inferences
- For a glow that reads against a dark scene: emissive 20 to 40 reads as a bright, unclipped glow (exposed 0.6 to 1.25); 60 to 150 reads white-hot with a visible halo (exposed 1.9 to 4.7); above about 200 it only adds halo size. The project's existing numbers (flame 15 to 45, sparks 60 to 90, embers 24 to 60, flash 40 to 60) are already in the right bands; the steam at 16 (make_fx.py line 352) is deliberately about half white.
- If a bloom that is too soft everywhere is the complaint, a threshold of about 1 (keeping bloom only above exposed 1, scene 32) would confine halos to the sparks and flash; this is a project-wide change and is the engine-documented meaning of the setting, not a tested result.
- An additive particle's visible brightness is its colour times alpha times overlap: stacked additive sprites sum, which is why the project already uses alpha composite for flame and smoke (docs/FACTS.md line 114).

### Gaps
- The tonemapper curve (filmic parameters, the project's contrast 1.07 and saturation 0.90) was not read, so display values above are pre-tonemap.

## P2.H Project status of the recommendations (make_fx.py read in full, plus the files it points to; line numbers are make_fx.py unless stated)

### Engine-verified / file-verified findings
- DONE: CPU sparks with collision (lines 357-383, `collide`, the engine `Collision` module with Restitution and Friction inputs; lines 398, 403, 408); bent-air ring (line 418 material `M_FXBentAir`, 2D offset refraction, make_fx_materials.py lines 283-287); ribbon blade trail (lines 425-446); muzzle flash and powder tongue (lines 260-264); blood (lines 308-325, drops, beads, mist, no persistence); water (328-343); steam (346-354); fire with an 8x8 flipbook of a simulated flame, sub-image blend and per-particle random start (lines 271-302, `book=(8,8)`, SubUVAnimation lines 133-141); sprite shadows off (line 194); dust motes as `TLM_SURFACE` translucent (make_fx_materials.py line 320-325); the black and white hall with only blood red (`Handoff/charge/make_charge_look.py` lines 6-11 and 63-81: post-process material at BL_SCENE_COLOR_AFTER_TONEMAPPING reading PostProcessInput0, key green mapped to red, spawned as an `APostProcessVolume` in `ACCharge.cpp` lines 314-326); figures' ink outline as a geometry shell (`ACFighter.cpp` lines 824-888, `M_FigureOutline`, `ac.OutlineCm` 0.3); global film grain 0.32, vignette 0.62, bloom 0.85, contrast 1.07, saturation 0.90, fixed exposure (make_sets.py lines 1787-1795); per-reel grade (`ACDirector.cpp` lines 2106-2220).
- PARTLY BUILT: particle light on embers (the failed attempt is not in the file; line 358 `LIGHTS` constant unused; lines 409-411 comment; see lighting_rendering.md P2.1); ribbon trail (only Material and bCastShadows set, line 441-443: tessellation, UV distribution and edge modes left at engine defaults); fire (no light flicker, no glow-through-window parameter, no spread parameter in this file: it is a single looping system with fixed rates, lines 271-302; `AACFire` in C++ owns two lamps per docs/FACTS.md line 115); flipbook fire has no motion-vector map and no cutout mode set (renderer values written are Material, Alignment, bCastShadows, PivotInUVSpace, SortMode, SubImageSize, bSubImageBlend only, lines 142-144).
- ABSENT in make_fx.py (as of this read): shell casings, bullet decals or scorch decals (only a `stain` material for blood at make_fx_materials.py line 220-229, not wired in this file), heat haze or distortion on fire, rain particles and splashes, mist under lamps, glass shards, dust puffs on impact, paper flying, curtain reaction, custom time dilation or solo components for effects, pooling (spawning is in C++; not read), effect types or scalability (no `EffectType` set in the file), film gate weave, scratches, flicker, light leaks, reel marks (only the engine's grain and vignette are used), selective colour outside the hall, window rain light function, fake interiors for windows, neon.

### Inferences
- The effects file uses sprite values in exposure-matched units and avoids brand-new machinery, so most gaps are additive (new systems or new materials) rather than rework.

### Gaps
- CORRECTION after grepping the C++ (`ACCombatSubsystem.cpp` lines 263-264, 286-287, 341-342, 435-436; `ACCharge.cpp` line 2229-2230): the one-shot systems (sparks, bullet cut, blood, shot, charge blood) ARE spawned with `SpawnSystemAtLocation(..., bAutoDestroy=true, bAutoActivate=false, ENCPoolMethod::AutoRelease)`, so pooling is DONE for them. The blade trail is `SpawnSystemAttached` (`ACFighter.cpp` line 1547). Water, pour, steam and glass in `ACDirector.cpp` (lines 444, 496, 2347, 3610) and `ACPlayer.cpp` (1535-1536) use the default (no pool). The game uses global time dilation for hit-stop and slow motion (`ACCombatSubsystem.cpp` line 594 `SetGlobalTimeDilation`), so every Niagara effect slows with the world unless it is a solo component with its own dilation (see P2.D).

## P2.I Effects timing tables and hit-stop (sources are blogs and one official publisher seminar; craft numbers are estimates)

### Takeaway
No GDC slide with an effects-artist frame table was retrievable (vault pages are login walls). The sourced numbers below are for hit-stop and flash length; per-phase effect tables are craft-knowledge estimates and are marked so.

### Cited Findings
- Hit-stop (both attacker and target freeze) by strength: light 2 to 4 frames, medium 4 to 8, heavy and parries 8 to 12 (at 60 fps); one source gives 30 to 50 ms light and 60 to 100 ms heavy (about 2 to 3 and 4 to 6 frames at 60 fps); screen shake light about 1 to 2 pixels decaying over about 100 ms, heavy 4 to 8 pixels over about 250 ms; freezing only the target looks like a hiccup — [search summary of game-feel guides including uhiyama-lab UE5 hitstop note](https://uhiyama-lab.com/en/notes/ue/game-feel-hit-feedback/) and [gamejuice hit-stop article](https://gamejuice.pages.dev/articles/hit-stop-frame-trick) (blog-grade; the search summary notes sources disagree).
- A publisher's own seminar describes a hypothetical design with 8, 12 and 16 frames of hit stop for light, medium and heavy, presented as one possible design, not a standard — [Capcom SF seminar column](https://game.capcom.com/cfn/sfv/column/131545?lang=en).
- Hit flash on the contact frame about 2 frames; whoosh 50 to 100 ms before contact; thud at contact; spawn the particle on the animation's marked hit frame via an event — [2D combat tips and mocap guide](https://mocaponline.com/blogs/mocap-news/animation-events-notifies-guide), [freegamesprites tips](https://freegamesprites.com/ar/news/game-feel-2d-combat-juice-tricks) (low authority).
- At 24 fps a punch example: 4 frames preparation, 2 snap, 1 contact, 5 recoil (12 total); a short hold before and after contact; a flipbook one-shot's peak frame held one or two extra frames for heavy hits — [studyraid action-beat guide](https://app.studyraid.com/en/read/99528/4466967/total-time-calculation-for-action-beats), [Fab listing for a 24 fps sprite pack](https://www.fab.com/listings/d7262787-53d0-4961-9fa9-a1caa899b8f6) (product listing).
- The realtimevfx muzzle flash thread: about 1 to 2 frames on screen (Pass 1).

### Inferences
- [estimate, craft knowledge, not sourced] Timing table at 60 fps for this game: tell (eye flare, ribbon appears) 6 to 12 frames; contact flash 1 to 3 frames at peak value; clash sparks 12 to 40 frames with 2 or 3 bursts 2 to 4 frames apart (the project's 0.035 s second burst is already about 2 frames, make_fx.py line 220); embers and smoke 40 to 120 frames; distortion ring 8 to 14 frames (the project's 0.2 s, 12 frames, is in range); muzzle flash 1 to 2 frames flash plus 6 to 10 frames of powder tongue (project: flash 0.06 to 0.08 s is 4 to 5 frames, a little long by the sourced 1 to 2 frame figure; the tongue 0.05 to 0.12 s is in range); slash arc 3 to 6 frames; explosion core 3 to 6 frames, fireball 20 to 40, smoke seconds.
- The project already runs hit-stop through global time dilation (ACCombatSubsystem.cpp line 594): effects slow with it. During a 2 to 12 frame freeze a sparks burst would freeze too; if sparks should keep moving through the freeze, spawn them solo with SetCustomTimeDilation (inverse of the world's dilation) as P2.D describes. Test first: it is not documented in the headers whether non-solo components follow global dilation.

### Gaps
- No effects-artist frame table with a named author could be retrieved; GDC Vault, Artstation breakdowns and YouTube transcripts were not reachable through the search tool in this run.

## P2.J Blood within a Teen rating, selective colour, destruction, smoke and fire, fluids, volumes, rain and wet surfaces, film artefacts

### Cited Findings
- ESRB Teen: the category may contain violence, suggestive themes, crude humour, mild sexual content, minimal blood and infrequent strong language; descriptor "Blood" is depiction of blood, "Blood and Gore" adds mutilation, "Animated Blood" is discoloured or unrealistic blood; descriptors are relative to the rating category, and the fan-wiki mapping of descriptors to Teen is unverified — [ESRB categories](https://www.esrb.org/about/categories.aspx), [StrategyWiki summary](https://strategywiki.org/wiki/Entertainment_Software_Rating_Board).
- Six-way lighting for smoke: bake directional lighting into six lightmaps per sprite (each lit from one direction), blend at runtime by scene lighting; reusable textures; looks flat; asymmetric smoke only right from one camera direction — [Unity VFX Graph six-way lighting manual](https://docs.unity3d.com/Packages/com.unity.visualeffectgraph@17.0/manual/six-way-lighting.html), [Unity blog](https://unity.com/blog/engine-platform/realistic-smoke-with-6-way-lighting-in-vfx-graph) (another engine; technique only), [realtimevfx 6-way WIP thread](https://realtimevfx.com/t/6-way-lightmap-wip/5457/20).
- Niagara Fluids: Epic says 2D suits games and 3D costs more memory and GPU (hero effects or cinematics), higher resolution costs performance, results can be baked to a flipbook — [Epic Niagara Fluids reference](https://dev.epicgames.com/documentation/unreal-engine/niagara-fluids-reference-in-unreal-engine). A forum report measured a default-resolution (200) 3D gas muzzle smoke at about 6 ms and baked it to a sim cache — [forum thread](https://forums.unrealengine.com/t/low-performance-with-cached-gas-simulations-niagara-fluids-3d-gas-sim/2177751). A blog gives 64 cubed about 1.8 ms and 128 cubed about 5.5 ms (unverified, one setup) — [Strayspark](https://www.strayspark.studio/blog/niagara-fluids-for-gameplay-beyond-vfx-2026).
- Heterogeneous volumes: experimental in the release notes; Niagara Fluids caches into Sparse Volume Textures; 5.6 reports of flicker and dotted thin smoke; smoke density about 0.025 to 0.075; `r.HeterogeneousVolumes.Jitter 0` as a jitter fix; volumes do not blend with each other — [Epic forum 5.6 report](https://forums.unrealengine.com/t/ue5-6-heterogenous-volumes-broken/2574937), [realtimevfx dotted smoke thread](https://realtimevfx.com/t/ue5-heterogeneous-volume-low-density-houdini-vdb-smoke-becomes-dotted-pixelated/31286), [Epic doc](https://dev.epicgames.com/documentation/unreal-engine/heterogeneous-volumes-in-unreal-engine).
- Destruction: leftover fragments cost performance and sleeping is not removal; Chaos Caching can replay recorded destruction; no direct benchmark of geometry collection against swapped pre-fractured meshes was found — [forum: remove unwanted fragments](https://forums.unrealengine.com/t/remove-unwanted-fragments-from-geometry-collection/2572474), [forum tutorial: keep cloth and destruction cheap in 5.8](https://forums.unrealengine.com/t/community-tutorial-how-to-keep-cloth-destruction-cheap-in-unreal-engine-5-8/2843205), [Epic destruction quick start](https://dev.epicgames.com/documentation/unreal-engine/destruction-quick-start).
- Local Fog Volumes: culled by screen tiles so cost resembles dynamic lights (scales with covered screen area; `r.LocalFogVolume.TileDebug`), cheaper than full volumetric fog; light shafts need volumetric fog on and scattering distribution near 0.9 with low global density and a higher directional light Volumetric Scattering Intensity; point and spot lights with Cast Volumetric Shadow cost about 3 times unshadowed ones; Volume-domain particles can add significant GPU cost by 3D overdraw — [Epic Local Fog Volumes](https://dev.epicgames.com/documentation/unreal-engine/local-fog-volumes-in-unreal-engine), [Epic Volumetric Fog](https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine), [forum: local fog vs volumetric material](https://forums.unrealengine.com/t/local-fog-volumes-vs-volumetric-material/2706942).
- Rain and wet: ripple flipbook with staggered starts, roughness scaled about 0.5 and lerped to 0 by a ripple mask, ripple data packed as radial gradient, X and Y normal and per-ripple time offset (Pass 1 sources).
- Film artefacts: commercial packs list grain, gate weave, exposure flicker, gate scratches, damage, halation; built-in grain reportedly failed in 5.4.4 for one user while post-process materials worked (Pass 1 sources). The project uses the built-in grain (make_sets.py line 1793, `FilmGrainIntensity` also in ACSettings.cpp lines 803-804).

### Engine-verified findings (5.9 source) relevant here
- `DistortionRendering.cpp`: `r.Refraction.Blur` default 0, rough refraction blur "only enabled when Substrate is enabled"; `r.Refraction.Blur.MaxStandardDeviationInScreenRatio` default 5. `TranslucentRendering.cpp` line 90: `r.SeparateTranslucencyScreenPercentage` default 100 ("larger numbers are possible"). `r.AllowSimpleLights` default 1. `r.Decal.StencilSizeThreshold` exists; `r.DBuffer` is read in the renderer. `r.VolumetricFog.GridPixelSize`, `r.VolumetricFog.GridSizeZ` exist; `r.LocalFogVolume.GlobalStartDistance` default 1000 cm. The translucency lighting volume cvars were renamed in 5.7: `r.TranslucencyLightingVolumeDim` is now `r.TranslucencyLightingVolume.Dim`, `r.TranslucencyVolumeBlur` is now `r.TranslucencyLightingVolume.Blur`, `r.TranslucentVolumeMinFOV` and `FOVSnapFactor` are now under `r.TranslucencyLightingVolume.` (deprecation table in `TranslucentLighting.cpp` lines 3636-3641; the outer-distance variable is also on the deprecation list with the same prefix change). So Pass 1's forum fix `r.TranslucencyLightingVolumeOuterDistance` needs the new name in 5.9: `r.TranslucencyLightingVolume.OuterDistance` (inferred from the pattern; confirm by typing it in the console).
- The 5.9 `Engine/Plugins/FX/NiagaraFluids` plugin ships Gas 2D and 3D, Liquid, Sand and ShallowWater templates, the 3D gas data channel `NDC_Grid3D_Gas`, and `VolumeTextures` content.

### Inferences (craft knowledge and estimates, not sourced; each with cost)
- Blood within Teen: keep the project's existing approach (brief drops and mist, nothing persists, make_fx.py lines 308-325; no pools). The ESRB wording "minimal blood" for Teen means a short red spray that fades is in range; "Blood and Gore" (mutilation) is not. A red tint that is stylised (the hall's key-green-to-red post pass) fits "Animated Blood" in intent but the descriptor choice is the rater's, not ours; do not claim a rating. Work: 0 (done).
- Selective colour: done in the hall by a key-green swap (Handoff/charge/make_charge_look.py). Extending it to the real court is a one-parameter change (the post material's amount via an MPC or material instance parameter on the post volume), 30 to 60 minutes; frame cost one full-screen pass, about 0.1 to 0.3 ms [estimate].
- Destruction: swap mesh (intact mesh replaced on hit by 2 to 3 pre-fractured parts as simple physics bodies, faded and destroyed after 2 s) is the cheapest, 1 to 2 hours per prop type; Chaos geometry collections only for one hero pane, 3 to 6 hours with fragment cleanup; glass: shards as Niagara mesh particles, 30 to 60 shards, `Collision` module, 1.5 s life, 1 to 2 hours; dust: 8 to 15 soft smoke sprites, 30 minutes. Curtains: a vertex-offset material (world position offset sine masked by height, strength from a parameter) beats cloth for a package, 1 hour; paper: plane mesh particles with `CurlNoiseForce` and `MeshRotationRate`, 1 hour.
- Fire and smoke upgrades by value: (1) add an emissive/flicker parameter and a point-light pool to the fire (the engine facts about light units are in lighting_rendering.md), 1 to 2 hours; (2) sprite `CutoutMode` on the flame flipbook, 15 minutes, frame cost down; (3) motion-vector flipbook (`FlipBook_MotionVectors` function exists, P2.F) smooths slow frames, needs a motion-vector texture from `fx_sim.py`, 2 to 4 hours; (4) six-way lit smoke: bake from the existing smoke simulation with `fx_sim.py` into two RGBA textures (six directions) and weigh by light direction dot products in the smoke material, 3 to 6 hours; the engine ships no six-way function, so it is custom; (5) heat haze: a short additive-free translucent sprite using the `bent air` machinery (RM_2D_OFFSET, make_fx_materials.py line 287) with a scrolling noise normal, 1 hour; (6) fluids: bake a 2D gas template to a flipbook rather than running it live, 3D only baked, 4 to 8 hours total, not recommended on a one-day clock.
- Rain and wet (to build; nothing ships): wetness function = darkened albedo and lowered roughness masked by a world-normal-Z test and a noise puddle mask, driven from a Material Parameter Collection (`CollectionParameter` node, P2.E), 1 to 2 hours, frame cost under 0.1 ms; rain streaks GPU sprites in a camera-following box, 1 to 2 hours, about 0.2 to 0.5 ms [estimate]; window drops: drop mask plus normal into 2D-offset refraction on the pane only where drops are, 2 to 3 hours, small cost; light function on the window light for moving shadows, 1 to 2 hours.
- Film artefacts in one post-process material at BL_SceneColorAfterTonemapping (so the upscaler does not smear it; P2.E): gate weave (UV offset up to about 0.0015 of the screen at 1 to 3 Hz plus a rare 0.004 jump), flicker (exposure multiply 1 plus or minus 0.03 at 8 to 12 Hz), scratches (1 to 3 thin vertical lines, 20 percent of frames, 1 to 3 frames each), dust (texture sampled at random offsets held 2 frames), reel marks (small corner circle for 6 frames), light leak (rare warm edge gradient). Texture sources without hand drawing: the project's own `noise_png()` (make_fx.py lines 31-52) or the `Noise` node. Time: 2 to 4 hours, cost 0.1 to 0.3 ms [estimate]; keep amplitude low so 1080p video compression keeps it. Drive all amounts from one MPC so the film can fade the work-print look in and out.

### Gaps
- No source for ESRB's current Teen blood wording beyond the category summary; no Epic text on six-way lit smoke in Unreal; no measured Niagara-fluids cost on a 4060; no benchmark of Chaos geometry collection against mesh swap.

## P2.K Measured and published costs (what exists)

### Cited Findings
- Overdraw: the cost of transparency grows with each layer; one user measured full-screen translucent overdraw at 4K costing about 0.4 ms per layer with the expensive surface-forward-shading mode on a 3080, and the cheapest translucency modes about 0.1 ms; a 5.4 thread reports 4 ms translucency in the editor against 36 ms on the target platform (profile on the target) — [Epic forum: optimization tips for translucency 5.4](https://forums.unrealengine.com/t/optimization-tips-for-translucency-5-4/2580638), [Epic: using transparency in materials](https://dev.epicgames.com/documentation/unreal-engine/using-transparency-in-unreal-engine-materials).
- `r.SeparateTranslucencyScreenPercentage` lowers separate-translucency resolution (known artefacts at 50, custom stencil incorrect when not 100, world-position UVs swim, and it is all-or-nothing; per-material "Separate Translucency" toggle is the work-around) — [forum thread](https://forums.unrealengine.com/t/r-separatetranslucencyscreenpercentage-bug-with-worldposition-as-uvs/355046), [CVar wiki](https://indxzero.github.io/ue544cvarwiki/articles/r.separatetranslucencyscreenpercentage).
- GPU against CPU particles: Epic documentation says GPU sims are usually more performant and allow more particles, CPU may suit small counts and gameplay interaction; one unofficial guide says GPU pays off at about 1000+ particles, another 10k+; no verified per-hardware benchmark exists — [Epic Niagara scalability and best practices](https://dev.epicgames.com/documentation/en-us/unreal-engine/scalability-and-best-practices-for-niagara), [forum: costs of GPU particles](https://forums.unrealengine.com/t/what-are-the-costs-of-gpu-particles/2653623).
- Niagara Fluids and volumes: see P2.J.
- Light counts on mid-range GPUs: only Epic's statement that particle lights cost more when larger and more numerous (Pass 1) and Local Fog Volume tile-culling parity with dynamic lights; no published ms per light count on a 4060-class GPU was found.

### Inferences
- The only budget numbers worth trusting are the project's own: capture `stat GPU` and `ProfileGPU` in a packaged run during the sparks, fire and rain scenes on the 4060 laptop (the project notes already say editor numbers mislead), 20 minutes.

### Gaps
- Refraction cost, translucency-lighting-mode costs and light-count costs on a 4060: not found as published numbers.

## P2.L Remaining subjects of the second message (one engine-verified fact, then a work estimate; craft knowledge unless a source is named)

- Custom depth and stencil effects: scene textures `PPI_CustomDepth` and `PPI_CustomStencil` exist (P2.E); the project already uses an inverted-hull shell for outlines, so stencil is needed only for selective post effects; cost minutes.
- Scene captures and render targets (mirrors, a film projected on a wall): `MaterialExpressionTextureSampleParameter2D` plus a render target, `SceneCaptureComponent2D`; engine bug noted for Substrate plus IOR refraction alpha in captures (5.8.1 report, Pass 1); 2 to 4 hours; frame cost of one extra scene render (about the cost of the view it captures at its resolution).
- Material parameter collections: `MaterialExpressionCollectionParameter` exists (P2.E): one MPC for fire spread, wetness, work-print strength and the black-and-white switch; 1 hour; negligible cost; update from C++ per frame.
- Dynamic material instances from C++: the project already uses scalar parameters on figures (`Line->SetScalarParameterValue`, ACFighter.cpp line 888); extend the pattern.
- Vertex animation textures and world-position-offset wind: engine functions SimpleGrassWind, SplineThicken, PivotPainter (P2.F) and `Spawn_MS_VertexAnimationTools_MorphTarget_Particles` (a spawn location module for VAT morph targets, Niagara module list P2.B); 1 to 3 hours for curtain sway.
- Runtime virtual textures: `SampleRuntimeVirtualTexture` Niagara module and `RuntimeVirtualTextureSample` material node exist; not worth it for this project (setup cost days).
- Mesh-based effects authored in Blender (slash arcs, shock rings): the project has a Blender MCP (listed in the session tools); a partial-torus or cylinder-section mesh with UVs along the arc, imported as a static mesh for a Niagara mesh renderer; 1 to 2 hours; the Niagara `UpwardMeshBurst` template and `MeshRotationRate` modules exist (P2.B).
- Texture authoring without hand drawing: `Noise`, `VectorNoise`, `GeneratedBand`, gradient functions and the project's numpy `noise_png()` (P2.F, make_fx.py); flipbooks by simulation (`fx_sim.py` already does this for flame).
- Generated-mesh clean-up: engine functions `HighPassFunction`/`HighPassTexture` (flatten baked lighting), `WorldAlignedTexture`/`TextureVariation` (seams), `Lerp_ScratchGrime` (wear), `PowerToRoughness` (roughness consistency) — all engine-verified names in P2.F; free external tools were not researched.
- Post-process stacking: several blendable materials on one volume run in the order of the volume's array (`Settings.WeightedBlendables.Array`, as the project's hall volume uses) within each blendable location; priority 50 volume used for the hall (ACCharge.cpp lines 321-325) — [order within a location was not verified in source].
- Lumen and emissive particles: additive particles are not lit or seen by Lumen; only real lights light the scene (lighting_rendering.md has the full account).

## P2.M Ranked lists

All work costs are estimates doubled per the project's rule only where noted; frame costs are estimates unless a source is named. Status per item comes from P2.H.

### Ten most valuable small changes (each under about 2 hours)
1. Embers' own light done the engine-correct way: a light renderer with inverse-squared falloff off or with colour scaled to the photometric convention in lighting_rendering.md, or four pooled point lights (status: partly built, make_fx.py lines 409-411). Work 1 to 2 h. Frame: under 0.2 ms [estimate]. The biggest visible gain: the cut lights the floor and his face.
2. Blade-trail ribbon polish: set TessellationMode Custom, Max Tessellation Factor 12 to 16, TessellationAngle 15 to 30, UV distribution "Non-Uniform Scale (By Total Length)" with Locked trailing edge, add the RibbonWidth curve and speed-driven alpha (status: partly built, lines 425-446; ribbon properties verified in P2.C). 45 min. Frame: negligible.
3. Sprite `CutoutMode` on the flame and smoke flipbooks (status: absent, lines 142-144; property verified P2.C). 15 to 30 min. Frame: lowers overdraw.
4. Muzzle flash length: shorten the flash life to 0.03 to 0.05 s (2 to 3 frames) and keep the tongue (status: done but long by the sourced 1 to 2 frame figure, lines 260-261). 10 min. Frame: none.
5. A bloom threshold of about 1 to confine halos to sparks and flash (project-wide, engine-documented meaning P2.G; try and look). 10 min. Frame: threshold pass adds a small cost.
6. One MPC for scene-wide states (fire spread, wetness, work-print strength, black-and-white amount) read via `CollectionParameter` (status: absent). 1 h. Frame: negligible.
7. Slow-motion-safe sparks: spawn the clash sparks solo with SetCustomTimeDilation so they keep moving through the hit-stop (status: absent; hit-stop uses global dilation, ACCombatSubsystem.cpp line 594); test first. 1 h. Frame: none.
8. Heat haze above the fire using the existing 2D-offset refraction material pattern (status: absent). 1 h. Frame: small (one translucent sprite, keep it small).
9. Film flicker and fine gate weave only (the two cheapest artefacts) in one after-tonemapping post material (status: absent; grain and vignette done). 1 to 2 h. Frame: 0.1 ms.
10. Spawn pooling for the remaining one-shots (water, pour, steam, glass in ACDirector.cpp and ACPlayer.cpp: add `ENCPoolMethod::AutoRelease`) and effect types with max distance for steam and dust (status: partly done). 45 min. Frame: removes spawn hitches.

### Ten most valuable larger changes (half a day to days; each with a fallback)
1. Fire as a driven system: one MPC parameter for spread, flicker curve to emissive on windows and to a pool of lights, smoke and embers rates scaled by spread (status: partly built). 4 to 8 h; fallback: fixed fire as now plus the lights. Frame: under 1 ms [estimate].
2. Rain and wet look for the street and house exterior: wetness function in the master, ripple flipbook generated by script (`noise_png`-style numpy), GPU rain box, splashes (status: absent). 6 to 10 h; fallback: wet roughness only. Frame: 0.3 to 0.8 ms [estimate].
3. Window rain drops (mask plus normal refraction) with a moving light function from the window light (status: absent; planned). 3 to 5 h. Frame: small.
4. Fake interiors and night windows using the engine's `InteriorCubemap` function (status: absent). 3 to 5 h; needs cubemaps (generated). Frame: small per window.
5. Full film-artefact material with an MPC to ramp it in and out (grain, weave, flicker, scratches, dust, reel marks, leader) (status: partly built: grain only). 3 to 5 h. Frame: 0.1 to 0.3 ms.
6. Smoke lit by the scene (six-way textures baked from the existing smoke simulation) for the burning house (status: absent). 4 to 8 h; fallback: current alpha-composite smoke with a darker colour ramp. Frame: similar to current smoke.
7. Glass shatter and impact dust set (swap mesh plus shards plus dust puff) used by the knife duel and the house (status: partly: a `Glass` system is spawned at ACPlayer.cpp lines 1535-1536, not in make_fx.py). 4 to 6 h. Frame: spikes only at the break.
8. Hit-impact kit by material: metal sparks (done), wood splinters (mesh particles), stone dust, flesh none; selected by a user variable (status: partly built). 3 to 5 h. Frame: small.
9. Mesh-based hero shapes authored in Blender: slash arc and shock ring meshes for the bullet cut and parry, with panning noise materials and dissolve (status: absent). 3 to 5 h. Frame: small.
10. Profile pass in a packaged run on the 4060 (stat GPU, ProfileGPU, `r.SeparateTranslucencyScreenPercentage` and cutout trials), then set Effect Types with max distance and instance caps (status: absent). 3 to 4 h. Frame: recovers whatever the other nine spend.

### Gaps (whole pass)
- Everything marked "estimate" lacks a published number. YouTube transcripts, GDC slide PDFs, Artstation breakdowns and Epic documentation pages could not be read in this run (JavaScript-rendered or login-walled); only search-result summaries were available for those, and the engine source stood in for documentation wherever it could.
