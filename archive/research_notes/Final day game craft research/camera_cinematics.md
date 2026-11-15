# Camera craft, cinematography and post-processing for a code-driven cinematic action game (UE 5.9 preview)

Method note. About 12 tool calls were made. The sources I could open are the Epic documentation (5.9 cinematic DoF page, post-process effects page), the Game Developer third-person camera article, GDC Vault listings, and film-rule explainers. The Epic C++ API pages and the GDC trauma-shake talk itself could not be read: the search only returned page titles, and the Game Developer summary of the talk does not mention trauma. Everything tagged **[unverified]** is from general craft or engine knowledge and must be checked against the 5.9 headers before it is relied on. Property names in `FPostProcessSettings` are from memory unless a cited page shows them. A repo grep found only 20 hits for post, DoF, shake and trace terms across four files (ACDirector, ACPlayer, ACSettings, ACCharge), so most of the items below are not built yet.

---

## Top ten actions for today

Ranked by score gained per hour. "Cost" means minutes of one C++ session. Each change is a console variable (`ac.*`) so the human can tune it by hand.

1. **Per-shot key and eye light for dark composed shots, plus a shadow lift (stops "nearly black" shots).**
   - Change: in each composed shot spawn or reuse one `USpotLightComponent` (or `ARectLight`) for the shot.
     - Place it 1.5 to 2.5 m from the subject, 30 to 45 degrees off the lens axis, 20 to 30 degrees above eye line.
     - Tint it to the practical in frame, 2700 K warm for lamps and 6500 K for moon.
     - Set `CastShadows=false` on the fill and `true` on the key.
     - Set `AttenuationRadius` to about 4 m, `InnerConeAngle` 15, `OuterConeAngle` 40.
     - Set intensity so the face lands at about 3:1 to 6:1 against the shadow side (estimate).
   - Add a small eye or fill light at -1 to -2 stops below the key, parented to the camera, with a short radius (about 3 m), no shadows, and `LightingChannels` set so it hits only the actors.
   - Add `FPostProcessSettings.ColorGradingLUT` or the shadow wheels: `bOverride_ColorGainShadows` / `ColorOffsetShadows`, with a lift of +0.005 to +0.015 (estimate). Do not touch `FilmBlackClip`, because Epic says it should not need adjusting ([Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine)).
   - Cost: 45 to 60 min. Risk: low. The fixed exposure of 5 means lights must be set in cd/m2 or lux terms that read at EV 5, so tune with one console variable `ac.ShotKey` as a multiplier.
   - Lifts: Visuals, Theme.

2. **Camera collision pass for small rooms: sphere sweep, asymmetric smoothing, hard clamp to the room box.**
   - Change: each tick, compute the desired camera position and sweep a sphere from the look-at pivot (shoulder height, not the capsule centre) to it with `UWorld::SweepSingleByChannel` and `FCollisionShape::MakeSphere(14)`, channel `ECC_Camera`, `bTraceComplex=false`. Radius 12 matches the spring arm's default ProbeSize **[unverified]**.
   - On a hit, snap the camera in at once: pull-in is instant, never smoothed, because smoothing in lets it clip through walls.
   - Ease back out with a critically damped spring at about 0.4 to 0.7 s time constant (`ac.CamOutTau`, estimate).
   - Add three whiskers: rays at plus and minus 35 degrees yaw from the boom, length arm + 20 cm. If a whisker hits, bias the desired yaw 10 to 25 degrees away from the hit, rate-limited to 60 degrees a second. This is the "camera whiskers" fix named in [Game Developer, third-person camera problems](https://www.gamedeveloper.com/design/third-person-camera-view-in-games-a-record-of-the-most-common-problems-in-modern-games-solutions-taken-from-new-and-retro-games).
   - Last, clamp the final position to the room's AABB shrunk by 25 cm (`FBox::ShrinkBy`), and fade or hide the player mesh when the arm is under 100 cm (already done per FACTS.md line 200).
   - Cost: 60 to 90 min. Risk: medium (a hard clamp can fight the sweep, so run the clamp after the sweep). Lifts: Gameplay, Fun, Visuals.

3. **Trauma-based shake replacing flat random shake (rotational first, tiny translation).**
   - Change: keep one float `Trauma` in 0 to 1. Add 0.25 on a light hit, 0.45 on a heavy blow, 0.6 on a gunshot or exact parry, and decay linearly at 1.0 to 1.5 per second. Shake amount is `Trauma^2` (or `^3` for tighter impacts).
   - Offsets: `yaw = MaxYaw * shake * FMath::PerlinNoise1D(Time * Freq + seedA)`, and likewise for pitch and roll with different seeds.
   - Starting numbers (estimates, from the common implementation of the trauma method **[unverified, not read in the GDC talk]**): max yaw 4 degrees, pitch 3, roll 2, frequency 12 to 18 Hz for impacts, translation at most 2 to 3 cm.
   - Comfort limits: roll is the nauseating channel, so cap it at 2 degrees and use roll only on big hits. Cap shake to zero in the first 150 ms after a cut so it does not read as a bad cut.
   - Apply it after the camera's own sway and collision, so shake never moves the camera into a wall.
   - The talk exists: Squirrel Eiserloh, GDC 2016, "Math for Game Programmers: Juicing Your Cameras With Math" covers shake, smoothing and split screen ([GDC Vault](https://gdcvault.com/play/1023146/Math-for-Game-Programmers-Juicing), [Game Developer summary](https://www.gamedeveloper.com/programming/video-sprucing-up-cameras-with-math)).
   - Cost: 30 to 45 min. Risk: low. Lifts: Fun, Visuals, Audio feel (sync to blow sounds).

4. **Aspect ratio as storytelling: the record is flat and boxed, the night is wide.**
   - Change: court "record" shots at 1.85:1 or 4:3 pillar-boxed with static camera, no sway, 50 mm; night play at 2.39:1 letterbox during composed beats and a thin 2.39 mask while fighting only if the human allows (the player keeps his screen otherwise).
   - Animate the bars between ratios over 0.4 to 0.6 s on a cue mark rather than hard cutting.
   - A director's cut that "widens" the frame is the most legible use of the theme.
   - Cost: 30 min if bars already exist. Risk: low. Lifts: Theme, Visuals, Ambition.

5. **Lens language table: pick lens by what the shot says, with sway tied to the lens.**
   - Court record: 50 mm equivalent, locked off, zero sway (objective).
   - Night play: 28 to 35 mm, hand-held sway amplitude 0.15 to 0.3 degrees (estimate). For faces use 85 mm, aperture around f/2 (Epic's example range for the Cine camera is f/1.4 to f/4 ([Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine))).
   - Duel in the bedroom: 24 to 28 mm for room readability, never wider than 20 mm because distortion makes the walls bend.
   - Roof duel: 40 to 50 mm with a long pull-back.
   - The 114 hall brawl: 35 mm high and behind the player.
   - Cost: 20 min of data entry into the shot table. Risk: low. Lifts: Visuals, Theme.

6. **B&W with red kept: colour-ratio mask in a post-process material (robust to exposure and to Niagara and decals).**
   - Change: one `UMaterial` with `MaterialDomain=PostProcess`, `BlendableLocation=BL_BeforeTonemapping`, fed from `SceneTexture:PostProcessInput0`.
   - Mask: `redness = saturate((R - max(G,B)) / max(R, 0.001))`, then `mask = smoothstep(0.45, 0.7, redness) * saturate(R*K)` where K gates out near-black noise.
   - Output: `lerp(dot(RGB, float3(0.2126,0.7152,0.0722)).xxx, RGB, mask)`, a scalar parameter `Amount` for the whole effect, and a second scalar `RedBoost` (1.0 to 1.4).
   - Why this and not custom depth or stencil: decals and Niagara particles (blood) do not write custom depth, and a hue-ratio mask is invariant to exposure. Forum sources describe custom depth and colour masks as the two routes, and warn that the material-level Desaturation node can shift luminance, so compute luma yourself ([UE forum threads, surfaced by search](https://forums.unrealengine.com/t/desaturate-multiple-areas-via-post-processing-material/628111)).
   - Drive it with a `UMaterialInstanceDynamic` weighted into `FPostProcessSettings.WeightedBlendables` so the brawl fades in and out.
   - Cost: 40 to 60 min (material built by the Python builder script). Risk: medium, because the material must be built through the project's Python pipeline. Lifts: Visuals, Theme, Level design.

7. **Cut grammar helpers: one function `CutTo(shot, matchScreenPos)` with a minimum shot length and a 30-degree check.**
   - Change: refuse (or log) any cut where the new camera is within 30 degrees of the previous azimuth around the subject AND within 20 mm of focal length, because it reads as a jump cut. The 30-degree and 20 mm/30 degree rule is defined in [Wikipedia, 30-degree rule](https://en.wikipedia.org/wiki/30-degree_rule).
   - Axial cuts (straight in or out) deliberately break it and can be used for emphasis.
   - Hold each composed shot at least 1.5 s for a close-up and 2.5 to 3 s for a new wide (estimate, **[unverified]**).
   - Keep the 180-degree line: store the axis between two fighters per scene and reject camera positions across it, except at a marked reversal beat.
   - Cost: 40 min. Risk: low. Lifts: Theme, Visuals.

8. **Smash cut on sound and J-cut audio.**
   - Change: start the next shot's sound 3 to 6 frames (50 to 100 ms at 60 fps) before the picture cut (J-cut), and for a smash cut cut picture exactly on the transient with the music hard-stopped. Use a 1-frame to 3-frame black or white dip only at the court-to-night boundary.
   - Cost: 20 to 30 min. Risk: low. Lifts: Audio, Theme, Fun.

9. **Motion blur and shutter angle: a cheap 180 degree shutter at 60 fps.**
   - Change: set `MotionBlurAmount` 0.5, `MotionBlurMax` 5 (percent of screen width), `MotionBlurTargetFPS` 48 to emulate a 180 degree shutter at 24 fps, or 60 for the player's camera so fast turns are not smeared (the Epic page says Target FPS makes blur independent of the frame rate and lower values give more blur ([Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine))).
   - The 180 degree rule gives an exposure of 1/48 s at 24 fps ([DIY Photography](https://www.diyphotography.net/?p=309010)); at 60 fps native, a 180 degree shutter would be 1/120 s, which is why 48 as a target FPS looks more filmic and a lower amount is needed for comfort **[inference]**.
   - Set `r.MotionBlurQuality` to 2 or 3 on the 4060 **[unverified]** and zero blur on the hit-stop frames.
   - Cost: 15 min. Risk: low (check the weapon trails for smear). Lifts: Visuals.

10. **Anamorphic touches, cheap only: horizontal bokeh squeeze, lens flare streak, light chromatic aberration and a subtle vignette on the composed shots.**
    - Change: set `LensFlareIntensity` 0.5 to 1.0 with `LensFlareThreshold` high (about 8 to 20 at exposure 5 **[estimate]**) so only lamps flare; `SceneFringeIntensity` 0.5 to 1.5 on composed shots only (Epic lists Intensity and Start Offset for chromatic aberration ([Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine))); `DepthOfFieldBladeCount` 7 to 9 and `DepthOfFieldMinFstop` 1.4 for round, soft discs (Epic says Number of Diaphragm Blades takes 4 to 16 ([Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine))).
    - Skip real panini and distortion today (see "Not for this jam").
    - Cost: 20 min. Risk: low, but flare can blow out against fixed exposure, so cap with `ac.Flare`. Lifts: Visuals, Theme.

Order by effort: do 1, 2, 3 first (about three hours), then 6 and 4 (about 1.5 hours), then the rest in the remaining time.

---

## Third-person camera failures and fixes in tight interiors

### Takeaway
Pull the camera in instantly and ease it out slowly, sweep with a sphere (not a ray) plus whiskers that steer the camera before it hits, and clamp to the room. A fixed room camera is the fallback only where the human's rule allows.

### Cited Findings
- Sphere colliders make the camera snap off walls and NPCs in narrow spaces; the article names "cut-out view" (let the camera pass through, with a cue) and "camera whiskers" (detect nearby objects and steer around them) as fixes — [Game Developer](https://www.gamedeveloper.com/design/third-person-camera-view-in-games-a-record-of-the-most-common-problems-in-modern-games-solutions-taken-from-new-and-retro-games)
- Dark Souls 3 style cameras sit too close, cling to big enemies' legs and bounce in tight areas; the article offers no number for camera distance — same source.
- For occlusion, dithering geometry near the camera (Witcher 3 foliage) is one fix and fixed cameras are another, at the cost of player control — same source.
- Batman: Arkham Asylum offsets the camera in exploration but centres and zooms out in combat and while sprinting; centring near doors or in fights is suggested — same source.
- Camera shake while sprinting can cause nausea; lateral rotation, vertical motion and too-fast or too-slow speeds are named — same source.
- A follow camera with delay that moves vertically only after a height threshold is described as stable — same source.
- The article gives no numeric values for any of these.

### Inferences
- A dithered or faded occluder is the cheapest "cut-out view" for a room: fade any prop that the line from pivot to camera passes through (material parameter `Fade`, 0.15 s), rather than moving the camera.
- For two fighters in a small room, the common approach is: pivot at a weighted midpoint (about 60 percent player, 40 percent opponent, estimate), boom length = base + 0.35 x separation (estimate), clamp the boom to a sweep, and rotate yaw so the opponent sits in the middle third of the frame. If the sweep returns less than 120 cm, raise the camera pitch (look more downward, 20 to 35 degrees) and widen FOV by up to 8 degrees instead of pushing through the wall.
- Lock-on vs soft assist: the project already has a soft assist (45 degrees a second maximum). Keep it. Hard lock-on takes the camera from the player, which his ruling forbids.
- Camera lag: use critically damped smoothing of the pivot, with a time constant of 0.12 to 0.2 s for position and 0.08 to 0.12 s for yaw (estimates, **[unverified]**), and never lag the collision correction.
- Fixed room camera: use only for the composed beats; in play it contradicts the human's ruling that the player keeps the camera.

### Gaps
- No numeric values for pull-in smoothing, lag or probe radius were found in a primary source. Spring arm defaults (ProbeSize 12, CameraLagSpeed 10) are from memory and unverified.
- The Epic `USpringArmComponent` API page could not be read.

---

## What the best-known talks say to avoid

### Takeaway
The best known list is John Nesky's "50 Camera Mistakes" (GDC 2014); the public page names only categories, so the detail is not citable here. The categories already match the tight-duel and crowd problems.

### Cited Findings
- "50 Camera Mistakes", GDC 2014, John Nesky (camera designer on Journey). The listing names the categories: disorienting the player and undermining their sense of direction, making distance harder to judge, breaking line of sight, causing simulation sickness, and being unhelpful or useless. It also says cameras can tell a story, but only after they meet the player's basic needs — [GDC Vault](https://gdcvault.com/play/1020460/50-Camera)
- Mark Haigh-Hutchinson's *Real-Time Cameras* (2009) is the main book on camera algorithms; its author died in 2009 — [Game Developer](https://www.gamedeveloper.com/programming/-real-time-cameras-and-mark-haigh-hutchinson), [Elsevier](https://shop.elsevier.com/books/real-time-cameras/haigh-hutchinson/978-0-12-311634-5)
- Eiserloh's 2016 talk covers screen shake, smoothing for a camera that lazily follows its player, and split screen — [Game Developer](https://www.gamedeveloper.com/programming/video-sprucing-up-cameras-with-math)

### Inferences
- Applied to a fast duel: keep both fighters and the attacker's weapon hand in frame (line of sight); do not rotate the camera faster than 45 degrees a second (already the cap) except on a player's own input (direction sense); show a ground cue (cue marks, a rug edge) for distance; keep the shake roll-free except on big hits (sickness).
- Applied to a crowd: the camera must be higher and farther (3.0 to 3.5 m up, pitch 25 to 35 degrees, estimate), the nearest enemy that is about to strike must be in frame with a screen-edge indicator for off-screen attackers, and the black-and-white look must keep the blood red readable (item 6).

### Gaps
- The 50 individual mistakes were not available (page lists categories only). The trauma-shake method was not confirmed from the talk.

---

## Shake done right, and Unreal's classes

### Takeaway
Do your own trauma shake from `FMath::PerlinNoise1D` for the player's camera (cheap, deterministic, no assets) and keep `UCameraShakeBase` for anything that must be an asset or must stack with the engine's own system.

### Cited Findings
- `APlayerCameraManager::StartCameraShake` has an overload taking a scale float, play space and rotation, and another taking `FAddCameraShakeParams`, both exposed under "Camera Shakes" — [Epic API, StartCameraShake](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/APlayerCameraManager/StartCameraShake)
- `UCameraShakeBase` has a `ShakeScale` multiplier valid while the shake is active — [UCameraShakeBase (Python API, 5.x)](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/CameraShakeBase)
- `UPerlinNoiseCameraShakePattern` (GameplayCameras) has per-channel amplitude and frequency; `UDefaultCameraShakeBase` uses a Perlin pattern by default — [UE 4.27 API](https://docs.unrealengine.com/4.27/en-US/API/Plugins/GameplayCameras/UPerlinNoiseCameraShakePattern/index.html), [DefaultCameraShakeBase](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/DefaultCameraShakeBase)
- Search found no complete C++ example of building a Perlin shake and starting it with a scale; check the headers in 5.9.

### Inferences
- C++ route (all **[unverified]** until compiled): create the class `UDefaultCameraShakeBase`, set its `RootShakePattern` to a `UPerlinNoiseCameraShakePattern` in a constructor of a `UCameraShakeBase` subclass (a C++ subclass, because no Blueprint assets are allowed), then call `PlayerCameraManager->StartCameraShake(Class, Scale)` with Scale = trauma-driven 0 to 1. Setting amplitudes: `RotationAmplitudeMultiplier`, `LocationAmplitudeMultiplier`, `Pitch/Yaw/Roll.Amplitude/Frequency`.
- Simpler and fully controllable: own trauma as in action 3, applied in whatever function already builds the final camera view. Keep it to one place so the shake cannot be applied twice.
- Perlin vs random: white-noise random shake reads as electronic jitter and "boil" (the human has banned jitter and boil); Perlin or smooth noise at 8 to 20 Hz reads as a body or camera-operator impact **[inference]**.
- Rotation vs translation: rotation is what a hand-held camera mostly does and costs the least comfort at small angles; translation at the lens shifts parallax and can clip into walls in a tight room, so keep it under 3 cm.

### Gaps
- No primary source for comfort limits (degrees, Hz). The numbers in action 3 are estimates.

---

## Film language: "director's cut" versus "the court's record"

### Takeaway
Make the two modes opposites in four independent channels: aspect ratio, lens and camera motion, colour and contrast, and light motivation. The audience reads the difference without a caption.

### Cited Findings
- The 180 degree shutter rule: shutter open half of each frame, 1/48 s at 24 fps; sources agree on the math and argue about its use at high frame rates — [DIY Photography](https://www.diyphotography.net/?p=309010), [ProVideo Coalition](https://provideocoalition.com/the-180-shutter-angle-rule-is-broken)
- Unreal's aperture does not change light intensity, so changing F-stop for depth of field never needs an exposure change — [Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)
- Cine camera filmback (Sensor Width and Height) affects field of view and aspect ratio; diaphragm blade count and curvature shape bokeh; shape simulation runs only at Epic and Cinematic scalability, lower levels fall back to circular bokeh of equal area — same page.

### Inferences
- The record: flat, cool (6500 to 7500 K grade), low contrast (`FilmSlope` slightly lower, about 0.8 to 0.85 instead of 0.88, **[estimate]**), 1.85:1 or 4:3 frame, locked-off 50 mm, deep focus (high F-stop, f/8 or more), no grain or vignette, even top light. "Objective, evidence."
- The cut: 2.39:1, 28 to 35 mm hand-held at night, f/1.8 to f/2.8 shallow focus, deep blacks, warm practical light against cold moon, grain on, vignette 0.3 to 0.4, motivated shadow.
- Light a face in the dark (**craft knowledge, [unverified]**): every light has a source in frame (lamp, window, fire); key from the practical side at 3:1 to 6:1 ratio; a small catchlight or eye light so the eyes read; cold rim from the moon side to separate the head from the background; let one side fall off to black rather than fill it to flat.
- Colour contrast: warm lamp (2700 K) against cold moon (about 7000 K) gives the "warm in the middle of cold" read; keep the dominant hue of each room to one family.

### Gaps
- No American Cinematographer or textbook text was fetched; lighting ratios and focal-length meanings are from general craft knowledge, not from a cited page.

---

## Unreal post-process settings at fixed exposure, and what is cheap on a 4060

### Takeaway
The cheap, high-value set is the film tone curve, grain, vignette, a little chromatic aberration, bloom (standard, not convolution), and DoF at a capped radius; local exposure, bloom convolution and wide DoF are the costly ones.

### Cited Findings
- Film tonemapper follows ACES: Slope sets S-curve steepness (higher darkens, lower lightens), Toe controls darks, Shoulder controls highlights, Black Clip and White Clip rarely need touching — [Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine)
- Local Exposure is edge-aware and helps interiors with bright windows; no property names or cost given — same page.
- Bloom convolution is shown in the docs without cost data — same page.
- Lens flare: Intensity, Tint, BokehSize (cost is radius squared), Threshold (set high to avoid blurring dark content), BokehShape — same page.
- Chromatic aberration: Intensity and Start Offset — same page.
- Film grain: Intensity, per-range intensities (Shadows, Midtones, Highlights), Shadows Max, Highlights Max, Texel Size, Texture — same page.
- Motion blur: Amount, Max, Target FPS, Per Object Size (default 4 percent; smaller radii cost more draw calls) — same page.
- DoF cost controls: `r.DOF.Kernel.MaxBackgroundRadius`, `r.DOF.Kernel.MaxForegroundRadius`, `r.DOF.Scatter.MaxSpriteRatio` — [Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)
- Aperture range for Cine camera: Min FStop (widest) and Max FStop (narrowest), Focus Method None, Manual or Tracking, Smooth Focus Changes with Focus Smoothing Interp Speed — same page.

### Inferences
- Field names in `FPostProcessSettings` (from memory, **[unverified]**, each needs its `bOverride_` flag): `FilmSlope`, `FilmToe`, `FilmShoulder`, `FilmGrainIntensity`, `VignetteIntensity`, `BloomMethod` (`BM_SOG` standard vs `BM_FFT` convolution), `MotionBlurAmount`, `MotionBlurMax`, `MotionBlurTargetFPS`, `SceneFringeIntensity`, `DepthOfFieldFstop`, `DepthOfFieldSensorWidth`, `DepthOfFieldFocalDistance`, `DepthOfFieldMinFstop`, `DepthOfFieldBladeCount`, `LensFlareIntensity`, `AutoExposureMethod = AEM_Manual`, `LocalExposureHighlightContrastScale` and `LocalExposureShadowContrastScale`.
- Cheap on a 4060 (estimate): tonemapper curve, grain, vignette, fringe, standard bloom, flares with a small BokehSize, a colour-grade LUT, a one-pass post material. Moderate: motion blur and DoF at Epic scalability. Expensive: FFT bloom convolution, wide near-field DoF, local exposure at high settings. Test any change in a packaged run, since the editor in the background draws about 11 fps.
- Panini: CORRECTED in the second pass. The console variables are `r.LensDistortion.Panini.D`, `r.LensDistortion.Panini.S` and `r.LensDistortion.Panini.ScreenFit`, defined in the installed engine's `Renderer/Private/PostProcess/LensDistortion.cpp` (the earlier `r.Upscale.Panini.*` name was wrong). They are console variables, not `FPostProcessSettings` fields. See "Second pass: verification" below.
- Because exposure is fixed at 5, flares, rims and glows are judged against that, so set flare `Threshold` above lamp luminance only.

### Gaps
- No performance numbers in ms were found. Local exposure and bloom convolution properties are not listed on the fetched page.

---

## Black and white with one colour kept

### Takeaway
A colour-ratio (redness) mask inside a post-process material at the before-tonemapping stage, with a hand-computed luma, is the robust route; custom depth and stencil fail on decals and particles.

### Cited Findings
- Forum answers list three approaches: per-material desaturation, custom-depth masks, and colour-based masks in the post-process material; they report that the material Desaturation node can shift luminance and that post-process desaturation is better for whole-scene grading — [UE forum](https://forums.unrealengine.com/t/desaturate-multiple-areas-via-post-processing-material/628111), [UE forum](https://forums.unrealengine.com/t/avoiding-postproc-desaturation-with-certain-surface-materials/8283), [aximmetry](https://my.aximmetry.com/post/3925-how-to-get-all-unreal-cooked-in-black-an)
- Most of these are UE3 or UE4 era; node names must be re-checked in 5.9.

### Inferences
- Staging (craft knowledge, **[unverified]**): keep the red area small in frame (under about 10 percent) so it reads as an accent; dress everything else neutral so no accidental red survives (skin tones have R above G, so the threshold must exceed skin redness, which is why the mask above starts at 0.45); make blood a deep saturated red with a small specular so it reads against grey; and in the grey, still put contrast in the light, not in the colour.
- Give the red a path: the blood, one prop, and the final burn of the fire in the next scene, so the colour returns as a story beat (a cue for the theme).

### Gaps
- No primary Epic page on this; mask thresholds are estimates to be tuned with a console variable.

---

## Cuts, transitions and blending

### Takeaway
Cut between gameplay and composed shots; blend only between two composed shots that share a subject. Cut on action and on sound, and keep each shot long enough to read.

### Cited Findings
- 30-degree rule: move at least 30 degrees around the subject between successive shots of it, or the cut reads as a jump cut; a related 20 mm focal-length rule; the axial cut breaks it deliberately; the 180-degree rule keeps the camera on one side of the axis of action — [Wikipedia](https://en.wikipedia.org/wiki/30-degree_rule), [No Film School](https://www.nofilmschool.com/30-degree-rule-dps-editors)
- Cinematic DoF in Unreal supports Tracking focus and Smooth Focus Changes — [Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)

### Inferences
- `APlayerController::SetViewTargetWithBlend(Actor, BlendTime, VTBlend_Cubic or VTBlend_EaseInOut, BlendExp 2 to 3, bLockOutgoing)`: use BlendTime 0 for a cut (the two cameras differ in place and lens); a 0.4 to 0.8 s EaseInOut only when the two cameras are within about 3 m and look at the same thing; `bLockOutgoing=true` when the outgoing camera is moving, so it freezes and does not drift during the blend **[unverified details]**. Return to the player: blend 0.25 to 0.4 s so he does not lose his heading, and snap the control rotation to the cut's look direction at the first frame.
- Match cut: place the incoming camera so the subject's screen position, scale and motion direction equal the outgoing one at the cut frame. In code: compute the subject's viewport position in the last frame, then solve the next camera's yaw and pitch so the subject projects to the same point.
- Shot length (estimates): close-up 1.0 to 2.0 s, medium 2 to 3 s, new wide 3 s or more. Dialogue shots hold until the line ends.

### Gaps
- No primary source on minimum shot lengths; numbers are craft estimates.

---



# Pass 2

# SECOND PASS (no time limit). Everything below is added to the first pass above; nothing above was removed except the old "Not for this jam" list, which is replaced by "Larger pieces" at the end.

Source labels used in this pass. "5.9 header" means the engine installed at `C:/Program Files/Epic Games/UE_5.9/Engine` (read directly, so exact). "Project" means `D:/code/UnrealGameJam/AsCharged` (read-only, file and line given). Web sources are linked. Anything still unproven is tagged **[estimate]**.

---

## Second pass: verification (replaces every "[unverified]" tag of the first pass)

### Takeaway
Nearly every class and field name I guessed in the first pass was right; two were wrong or incomplete (the Panini console variable names, and the `StartCameraShake` and `Squeeze` details). The exact names, types and defaults are below, read from the installed 5.9 headers.

### Cited Findings (installed UE 5.9 headers)
- **Camera shake base.** `UCameraShakeBase` has `bSingleInstance` (restarts the timer if the same class plays again), a transient `ShakeScale`, `GetRootShakePattern()`, `SetRootShakePattern(UCameraShakePattern*)` and a template `ChangeRootShakePattern<ShakePatternType>()` that does `NewObject` and sets it. `RootShakePattern` itself is private. — [CameraShakeBase.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/CameraShakeBase.h)
- **Pattern update parameters.** The update params carry `ShakeScale` and `DynamicScale`, and `GetTotalScale()` is `max(ShakeScale * DynamicScale, 0)`. The pattern result (`FCameraShakePatternUpdateResult`) can also carry post-process settings and a `PostProcessBlendWeight`, so a shake can drive post effects. — same header.
- **Perlin pattern (exact).** `UPerlinNoiseCameraShakePattern` (plugin `EngineCameras`, derives `USimpleCameraShakePattern`) has `LocationAmplitudeMultiplier`, `LocationFrequencyMultiplier`, `X`, `Y`, `Z`, `RotationAmplitudeMultiplier`, `RotationFrequencyMultiplier`, `Pitch`, `Yaw`, `Roll` and `FOV`. Each of `X Y Z Pitch Yaw Roll FOV` is an `FPerlinNoiseShaker` with only `Amplitude` (default 1) and `Frequency` (default 1). Simple pattern timing: `Duration` 1.0, `BlendInTime` 0.2, `BlendOutTime` 0.2. — [PerlinNoiseCameraShakePattern.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Plugins/Cameras/EngineCameras/Source/EngineCameras/Public/Shakes/PerlinNoiseCameraShakePattern.h), `SimpleCameraShakePattern.h` in the same folder.
- **Other shake classes in the plugin:** `UWaveOscillatorCameraShakePattern`, `UCompositeCameraShakePattern`, `UDefaultCameraShakeBase`, `ULegacyCameraShake`. (Seen as generated headers under `Plugins/Cameras/EngineCameras/Intermediate`.) The shake player is `UCameraModifier_CameraShake` in `Classes/Camera/`.
- **Starting a shake (exact signatures).** `virtual UCameraShakeBase* APlayerCameraManager::StartCameraShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale = 1.f, ECameraShakePlaySpace PlaySpace = ECameraShakePlaySpace::CameraLocal, FRotator UserPlaySpaceRot = FRotator::ZeroRotator)`, plus `StartCameraShakeFromSource(..., UCameraShakeSourceComponent*, ...)` (distance-attenuated shakes) and an overload taking `const FAddCameraShakeParams&`. — [PlayerCameraManager.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/PlayerCameraManager.h)
- **View target blends (exact).** `EViewTargetBlendFunction` = `VTBlend_Linear, VTBlend_Cubic, VTBlend_EaseIn, VTBlend_EaseOut, VTBlend_EaseInOut, VTBlend_PreBlended`. `FViewTargetTransitionParams` fields: `BlendTime` (0 means no blending), `BlendFunction` (default `VTBlend_Cubic`), `BlendExp` (default 2), `bLockOutgoing` ("lock outgoing viewtarget to last frame's camera POV... useful if you plan to teleport the old viewtarget"). Header text notes `VTBlend_EaseIn` accelerates at once and decelerates into the target (the names are the engine's own, and read oddly). — same header.
- **Camera modifiers.** `UCameraModifier` has `bDisabled`, `Priority` (0 highest, 255 lowest), `AlphaInTime`, and `virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)`. `APlayerCameraManager` has `AddCameraModifierToList`, `ApplyCameraModifiers`, `UpdateViewTarget`, `BlendViewTargets`, `LimitViewPitch/Yaw`, `ViewPitchMin`, `ViewYawMax`, and a post-process cache (`AddCachedPPBlend`, `PostProcessBlendCache`). — same header, `CameraModifier.h`.
- **Minimal view info.** `FMinimalViewInfo` has `Location`, `Rotation`, `FOV`, `AspectRatio`, `bConstrainAspectRatio` ("black bars will be added if the destination view has a different aspect ratio than this camera requested"), `PerspectiveNearClipPlane`, `PostProcessBlendWeight`, `PostProcessSettings`, `OffCenterProjectionOffset`, `OverscanResolutionFraction`, `CropFraction`, `AsymmetricCropFraction`. — [CameraTypes.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/CameraTypes.h)
- **Spring arm (exact).** Constructor defaults in the engine source: `TargetArmLength 300`, `ProbeSize 12`, `ProbeChannel ECC_Camera`, `bUseCameraLagSubstepping true`, `CameraLagSpeed 10`, `CameraRotationLagSpeed 10`, `CameraLagMaxTimeStep 1/60`, `CameraLagMaxDistance 0`. The collision test is `SweepSingleByChannel` from the arm origin to the desired location with `FCollisionShape::MakeSphere(ProbeSize)`. **`BlendLocations` simply returns the hit location if something was hit, else the desired location, so the stock arm snaps in AND snaps back out in one frame; the only smoothing is the lag applied to the desired location before the sweep.** Public API: `IsCollisionFixApplied()`, `GetUnfixedCameraPosition()`, `GetTargetRotation()`. — [SpringArmComponent.cpp](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Private/GameFramework/SpringArmComponent.cpp), [SpringArmComponent.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/GameFramework/SpringArmComponent.h)
- **Post-process settings (exact field names, all need `bOverride_<Name> = true`).** `FilmSlope`, `FilmToe`, `FilmShoulder`, `FilmBlackClip`, `FilmWhiteClip`, `TonemappingMethod` (`ETonemappingMethod::Default / Filmic / StandardACES`), `ToneCurveAmount`, `BlueCorrection`, `ExpandGamut`, `WhiteTemp`, `WhiteTint`, `ColorSaturation`, `ColorContrast`, `ColorGamma`, `ColorGain`, `ColorOffset` (each also `...Shadows`, `...Midtones`, `...Highlights`; all `FVector4`, W is the master), `SceneColorTint`, `ColorGradingLUT`, `ColorGradingIntensity`, `SceneFringeIntensity` (percent, UI 0 to 5), `ChromaticAberrationStartOffset`, `BloomMethod` (`BM_SOG` standard, `BM_FFT` convolution), `BloomIntensity`, `BloomThreshold`, `BloomSizeScale`, `BloomConvolutionTexture` and `BloomConvolution*`, `BloomDirtMask*`, `LensFlareIntensity`, `LensFlareTint`, `LensFlareBokehSize`, `LensFlareThreshold`, `LensFlareBokehShape`, `LensFlareTints[8]`, `VignetteIntensity`, `VignetteColor`, `VignetteSoftness`, `VignetteTexture`, `Sharpen`, `FilmGrainIntensity`, `FilmGrainIntensityShadows/Midtones/Highlights`, `FilmGrainShadowsMax`, `FilmGrainHighlightsMin/Max`, `FilmGrainTexture`, `MotionBlurAmount` (0 to 1), `MotionBlurMax` (percent of screen width), `MotionBlurTargetFPS` (int, 0 to 120), `MotionBlurPerObjectSize`, `AutoExposureMethod` (`AEM_Histogram / AEM_Basic / AEM_Manual`), `AutoExposureMinBrightness`, `AutoExposureMaxBrightness`, `AutoExposureBias`, `AutoExposureSpeedUp/Down`, `LocalExposureHighlightContrastScale`, `LocalExposureShadowContrastScale`, `LocalExposureDetailStrength`, `LocalExposureBlurredLuminanceBlend`, `LocalExposureMiddleGreyBias`, and the depth-of-field set: `DepthOfFieldEnabled`, `DepthOfFieldFstop`, `DepthOfFieldMinFstop`, `DepthOfFieldBladeCount` (4 to 16), `DepthOfFieldSensorWidth` (mm), `DepthOfFieldSqueezeFactor` (1.0 to 2.0, "emulates the properties of anamorphic lenses"), `DepthOfFieldFocalDistance` (cm), `DepthOfFieldPetzvalBokeh` (-10 to 10, "swirly bokeh" when positive), `DepthOfFieldPetzvalBokehFalloff`, `DepthOfFieldBarrelRadius`, `DepthOfFieldBarrelLength` (cat's-eye bokeh), `DepthOfFieldMatteBoxFlags[3]`, `DepthOfFieldAspectRatioScalar`. — [Scene.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Engine/Scene.h)
- **Header comments with numbers.** Film Slope, Toe, Shoulder, Black Clip, White Clip are all UI 0 to 1; Black Clip "should remain 0". Chromatic aberration is "in percent". Local exposure: "Value less than 1 will enable local exposure. Good values are usually in the range 0.6 .. 1.0"; Blurred Luminance Blend good range 0.4 to 0.6; Detail Strength "should be 1 in most cases"; Middle Grey Bias is logarithmic (-1 is 2x darker). Motion blur Target FPS: "Higher target FPS results in shorter frames, which means shorter shutter times and less motion blur." — Scene.h.
- **Tonemapper.** `StandardACES` uses ACES 2.0 by default; "Film Slope, Toe, Shoulder, Black Clip, and White Clip currently do not apply" to it, and `r.HDR.Aces.Version` 1 selects ACES 1.3. So the project's film-curve controls only act with `ETonemappingMethod::Filmic` (or Default if the project default is Filmic). — Scene.h lines 74 to 82.
- **Bloom convolution.** The header comment calls `BM_FFT` "intended for cinematics (too expensive for games)". — Scene.h line 58.
- **Panini.** CORRECTED: the console variables are `r.LensDistortion.Panini.D`, `.S` and `.ScreenFit` in `Renderer/Private/PostProcess/LensDistortion.cpp` (first pass said `r.Upscale.Panini`, which was wrong).
- **Cine camera (exact).** `UCineCameraComponent` has `Filmback` (`FCameraFilmbackSettings`: `SensorWidth`, `SensorHeight`, `SensorHorizontalOffset`, `SensorVerticalOffset`, `SensorAspectRatio`), `LensSettings` (`FCameraLensSettings`: `MinFocalLength`, `MaxFocalLength`, `MinFStop`, `MaxFStop`, `MinimumFocusDistance`, `SqueezeFactor`, `DiaphragmBladeCount`), `FocusSettings` (`FCameraFocusSettings`: `ManualFocusDistance`, `TrackingFocusSettings`, `FocusSmoothingInterpSpeed`, `FocusOffset`), `CropSettings`, `CurrentFocalLength`, `CurrentAperture`, read-only `CurrentFocusDistance`. Project settings in `UCineCameraSettings` hold lens and filmback presets (`DefaultLensFocalLength`, `DefaultLensFStop`, `LensPresets`, `FilmbackPresets`). — [CineCameraComponent.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/CinematicCamera/Public/CineCameraComponent.h), `CineCameraSettings.h` (same folder).
- **Rigs.** `ACameraRig_Rail` has `CurrentPositionOnRail`, `bLockOrientationToRail`, `GetRailSplineComponent()` and a mount; `ACameraRig_Crane` has `CranePitch`, `CraneYaw`, `CraneArmLength`, `bLockMountPitch`, `bLockMountYaw` and a `CraneCameraMount`. Both are plain C++ actors driven by setting a float. — `CameraRig_Rail.h`, `CameraRig_Crane.h`.
- **Gameplay Cameras plugin (present in 5.9 install).** `Plugins/Cameras/GameplayCameras` contains: `UGameplayCamerasPlayerCameraManager` (a `APlayerCameraManager` subclass that runs the system, with `EGameplayCameraComponentActivationMode::Push / InsertOrPush` and `EGameplayCamerasViewRotationMode::None / PreviewUpdate`), `UGameplayCameraComponent` (holds a `FCameraAssetReference CameraReference`), `AGameplayCameraActor`, `UGameplayCameraRigComponent`, camera directors (`SingleCameraDirector`, `PriorityQueueCameraDirector`, `StateTreeCameraDirector`), transition conditions, and node types: Blends (`Smooth`, `Pop`, `Linear`, `Easing`, `Orbit`, `Interrupted`, `Reverse`, `LocationRotation`), Collision (`CollisionPushCameraNode` and `OcclusionMaterialCameraNode`), Common (`BoomArm`, `DampenPosition`, `DampenRotation`, `FieldOfView`, `LensParameters`, `Filmback`, `PostProcess`, `AutoFocus`, `TargetRayCast`, `ClippingPlanes`, `SetLocation`, `SetRotation`, `Offset`, `Spline*`, `FirstPerson`), Framing (`DollyFraming`, `PanningFraming`, `CameraFramingZone`), Input (`InputAccumulator2D`, `AutoRotateInput2D`, `DrivenControlRotation`), Shakes (`PerlinNoiseLocationShake`, `PerlinNoiseRotationShake`, `EnvelopeShake`, `CompositeShake`, `CameraShake`). `CollisionPushCameraNode` has `SafePosition` (default Pivot), `SafePositionOffset`, `CollisionSphereRadius`, `CollisionChannel` (default `ECC_Camera`), separate `PushInterpolator` and `PullInterpolator`, and `bRunAsyncCollision`. — files under `Plugins/Cameras/GameplayCameras/Source/GameplayCameras/Public/`. (The Epic documentation pages for it returned only a table of contents; the header read is the source.)
- **Epic exposure doc.** With Min Brightness equal to Max Brightness, auto exposure is disabled; manual exposure is `1/(2^(EV100 + compensation))`; when "Extend default luminance range" is on, Min/Max Brightness become Min/Max EV100; middle grey is the 18 percent reference. — [Epic, exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)
- **Epic colour doc.** Film defaults Slope 0.88, Toe 0.55, Shoulder 0.26, Black Clip 0, White Clip 0.04; grading runs in scene-referred linear before tone mapping; a LUT is applied after tone mapping in LDR and "doesn't translate to HDR"; "Don't use Gain to adjust exposure"; small Offset changes lift shadows. — [Epic, colour grading and the filmic tonemapper](https://dev.epicgames.com/documentation/en-us/unreal-engine/color-grading-and-the-filmic-tonemapper-in-unreal-engine)

### Inferences
- The project's `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True` is set (`AsCharged/Config/DefaultEngine.ini:7`), so the project's Min and Max Brightness of 5 (set in `Scripts/make_sets.py` "Fixed exposure") are EV100 values, not cd/m2. That is why "a mid grey of 5" is an EV100 of 5 (fixed exposure of 2^-(5)): see "Exposure method" below.
- Because `StandardACES` ignores the film-curve controls, any recommendation that moves `FilmSlope`, `FilmToe` or `FilmShoulder` first needs `TonemappingMethod` to be `Filmic`. The project already writes `FilmToe` (ACSettings.cpp:812-813) so it presumably is.

### Gaps
- Defaults for `DepthOfFieldSensorWidth` and for `ProbeSize` on the player's own boom were not both read (the engine default is 12; the project sets 10 then overrides with `ac.CamProbe` 18).
- The Epic doc pages for Gameplay Cameras and Camera Shakes returned only a heading list; exact behaviour was taken from the headers.

---

## Project status of each first-pass recommendation (read-only, file and line)

Legend: DONE = built as described; PARTLY = something close exists; ABSENT = nothing found by search. "Not checked" means I did not read that code.

| # | First-pass recommendation | Status | Evidence |
|---|---|---|---|
| 1 | Per-shot key and eye light, shadow lift | PARTLY | `Scripts/make_sets.py:313` `kicker()` is a figure-only light on lighting channel 1 (no shadows, radius 460), `:331` `spot()`; lights are set in candela (`:300`). The hall's lamps and a `FollowSpot` are code-made (`ACCharge.cpp:264`, `:277`). No light is tied to a composed shot or to the camera, and no shadow lift exists: the night grade only tints shadows (`ACDirector.cpp:2126` `ColorGainShadows`); the global look sets no `ColorOffsetShadows` (`make_sets.py:1422-1430`). |
| 2 | Camera collision v2 | PARTLY | Spring arm `ACPlayer.cpp:106-114`; probe radius `ac.CamProbe` 18 (`ACTuning.cpp:63`, applied `ACPlayer.cpp:532`); lag `ac.CamLag` 9 (`ACTuning.cpp:79`); rooms' walls stop the camera (`docs/FACTS.md:197-202`); his mesh hides under 60 or 75 cm only when a wall pushed the camera (`ACPlayer.cpp:629-655`). ABSENT: whiskers, eased pull-back (the engine arm snaps out in one frame, `SpringArmComponent.cpp:227-230`), room-box clamp, occluder fade. Composed shots do something else: they lift the walls between camera and subject (`ACDirector.cpp:953-958`, `LiftWallsBetween`). |
| 3 | Trauma shake | PARTLY | `ACPlayer.cpp:606-624` and `Kick()` at `:807-816`: a "kick" amount that decays at 6 per second (about 0.17 s), squared (`K = KickAmount * KickAmount`, which is the trauma-squared rule), capped at 1.6, direction random, but the oscillation is sine at 61, 47, 53 rad/s (about 9.7, 7.5, 8.4 Hz) not Perlin, plus 35 percent sine on top; roll is 0.6 of the kick. Hand-held is Perlin (`FMath::PerlinNoise1D`) at 0.23 to 0.31 Hz, 0.22/0.30/0.12 degrees, times 1 to 2.5 as health drops (`:612-623`, `ac.Handheld`). Composed shots and the 141 lane have no shake: the lane only widens the lens (`ACCharge.cpp:1965-1968`). No decay or amplitude variables are exposed (constants). |
| 4 | Aspect ratio as story | PARTLY | Bars are HUD rectangles of 11.5 percent of the height top and bottom (`ACHUD.cpp:753-758`), which leaves 2.31:1 on a 16:9 screen; they "snap on with the cut", same bars for every composed shot (court and night alike); flag set in `ACDirector.cpp:936` and cleared `:969`. No pillarbox, no animated change, no ratio difference between the record and the night. The scene is still rendered 16:9 under the bars, and shots are made with `constrain_aspect_ratio False` (`make_sets.py:353`). |
| 5 | Lens table | PARTLY | Horizontal FOV, not millimetres: night 78 (`ACTuning.cpp:69`), aim 55 (`:75`), the exhibit shot 38 (`ACPlayer.cpp:603`), each shot takes a `lens` argument (`make_sets.py:347-355`). Punch -6 and run +4 are done (`ACPlayer.cpp:537-541`). There is no written court-versus-night lens policy (shot values not read). |
| 6 | B&W with red kept | ABSENT (by search) | No post-process material, no `WeightedBlendables`, no per-hall saturation anywhere in `Source/` or `Scripts/` (only the global 0.90 at `make_sets.py:1429`, the court grade 0.80 at `ACDirector.cpp:2118` and the player's slider `ACSettings.cpp:801-804`). `ac.ChargeBlood` exists (`ACCharge.cpp:75`). The hall's black and white may be done in materials by the lane; I did not find or verify that. |
| 7 | Cut grammar (30 degrees, 180 line, shot length) | ABSENT | `AACDirector::Cut` (`ACDirector.cpp:927-959`) takes a tag, a focus tag and a blend time, and does no angle, axis or minimum-length check. |
| 8 | Smash cut / J-cut audio | Not checked | Audio code (`ACSoundBank.cpp`) not read. Hitstop exists (`ACDirector.cpp:1974`, `:3080`; `ACPlayer.cpp:1048`; `ACCharge.cpp:1178-1192`). |
| 9 | Motion blur / shutter | PARTLY | Global look has `motion_blur_amount 0` (`make_sets.py:1424`); the settings menu can turn on 0.5 (`ACSettings.cpp:794-795`). `MotionBlurTargetFPS` and `MotionBlurMax` are never set. |
| 10 | Anamorphic touches | ABSENT | Searches for `SceneFringe`, `LensFlare`, `DepthOfFieldBladeCount`, `DepthOfFieldMinFstop`, `DepthOfFieldSqueezeFactor`, `DepthOfFieldSensorWidth`, `FilmSlope` found nothing in `Source/`. DoF uses `DepthOfFieldFstop` and `FocalDistance` only (`ACPlayer.cpp:556-559`, `ACDirector.cpp:2078-2082`). |
| - | Focus on the speaker (not in the top ten) | DONE | `ACDirector.cpp:2032-2083` (`TickFocus`, `ac.Focus` 2.2) and the aim focus `ACPlayer.cpp:543-566`. Note: `DepthOfFieldSensorWidth` is not set, so the f-stop's look depends on the engine default sensor. |
| - | Grade per reel | DONE | `ACDirector.cpp:2085-2138` (`ApplyReelGrade`, volume priority 1, unbound). |
| - | Gentle camera assist | DONE | `ACPlayer.cpp:567-595` (`ac.CamAssist`, 45 degrees a second, never within 150 cm, only 0.6 s after the mouse is left alone). |
| - | Punch and run widen | DONE | `ACPlayer.cpp:534-542` (`ac.Punch`, `ac.RunWiden`). |
| - | View-target cuts and blends | DONE (simple) | Hard cuts use `SetViewTarget` plus `SetGameCameraCutThisFrame` (`ACDirector.cpp:946-951`), blends `SetViewTargetWithBlend(..., VTBlend_EaseInOut, 2.0f)` (`:943`, `:976`). |

---

# THE SECOND RANKED LIST: the ten most valuable larger changes

Ranked by score gained per day of work (estimates, doubled as the project's rules require). "Conflict" marks where the item touches the ruling that the player keeps the camera. Details and how-to for every item are in "Larger pieces" at the end.

1. **A data-driven shot grammar for composed shots** (about 2 to 3 days). One struct per shot (subject, camera relation, lens, focus rule, key light, grade, bars ratio, hold time) evaluated against live positions, with a 180-degree line and 30-degree check built in. Lifts Visuals, Theme, Level design and progression. Status: ABSENT (shots are fixed actors placed by `make_sets.py`, `Cut()` is tag-driven). Conflict: none (story shots only).
2. **A two-fighter framing camera for the free camera in duels** (about 1.5 to 2 days). Weighted pivot, separation-driven arm, pitch and FOV, room-box clamp, player yaw always wins. Lifts Gameplay, Fun, Visuals. Status: PARTLY (assist at `ACPlayer.cpp:567-595` turns toward a committing attacker only). Conflict: yes, but only if it overrides his yaw; design it to bias, never to steal.
3. **Room-aware collision v2** (about 1 to 1.5 days): pre-baked room boxes, whiskers, asymmetric push/pull, occluder dithering. Lifts Gameplay, Visuals, Level design. Status: PARTLY.
4. **The "two cuts of one scene" device: split screen or picture-in-picture from scene captures** (about 2 to 3 days). Lifts Theme, Ambition and innovation (the strongest theme idea in this list). Status: ABSENT. Conflict: none if it plays in a story beat.
5. **Black and white with red kept as a full pipeline** (about 1 day), including a stencil option for a prop that must stay red and a record-to-cut transition. Lifts Visuals, Theme. Status: ABSENT by search.
6. **Cine-camera lens kit for composed shots** (about 0.5 to 1 day): replace `ACameraActor` with `ACineCameraActor`, real focal length, S35 filmback, f-stop, tracked focus, anamorphic squeeze, blade count. Lifts Visuals. Status: ABSENT. Note: `make_sets.py` is the driver's file.
7. **Crowd-fight camera** (about 1.5 days): threat-aware framing, arm and height from crowd density, off-screen attacker cues. Lifts Gameplay, Fun. Status: ABSENT (the hall uses `ac.CamArm` override only, `ACCharge.cpp:54`).
8. **Time remapping as camera language** (about 0.5 to 1 day): slow-motion ramps on an exact parry, a kill, a bullet cut, with camera push and audio pitch. Lifts Fun, Audio, Visuals. Status: PARTLY (hit-stop exists; no ramps).
9. **Trailer and photo-mode capture without Sequencer** (about 1 day): a free camera, a spline rail, `HighResShot`, a fixed-step frame dump. Lifts the 30 to 60 s submission video, therefore every visual category and the Glass Box log. Status: ABSENT (not searched for tooling in `tools/`).
10. **Move the player's camera onto the Gameplay Cameras plugin** (about 3 to 5 days, high risk on a preview engine). I rank it last: highest ceiling for Gameplay (framing nodes, push/pull collision, blends) but the lowest score per day. See "Larger pieces".

---

## Camera systems architecture

### Takeaway
All camera work in a C++-only project goes through one chain: the view target's `CalcCamera`, then `APlayerCameraManager::UpdateViewTarget`, then camera modifiers (including shakes), then the post-process blend cache. Put each effect at its right link of the chain and the effects stack without fighting.

### Cited Findings
- The chain is `UpdateViewTarget` (per view target), `BlendViewTargets` (during a blend), `ApplyCameraModifiers` (priority-ordered `UCameraModifier::ModifyCamera`, where shakes live). — [PlayerCameraManager.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/PlayerCameraManager.h), [CameraModifier.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/CameraModifier.h)
- `FMinimalViewInfo` is the single bag of camera state (location, rotation, FOV, aspect, post-process). — [CameraTypes.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Camera/CameraTypes.h)
- `bLockOutgoing` freezes the outgoing camera for the rest of a blend; `VTBlend_PreBlended` tells the engine the game already blended. — PlayerCameraManager.h.
- The Gameplay Cameras plugin is a node-graph evaluator with its own player camera manager; it needs `UCameraAsset` data (authored in the editor) and so is a larger change (see below). Transitions between rigs use blend nodes (smooth, pop, linear, easing, orbit, interrupted, reverse). — plugin headers (see verification section).
- Cine rigs: `ACameraRig_Rail` (spline plus `CurrentPositionOnRail`) and `ACameraRig_Crane` (`CranePitch`, `CraneYaw`, `CraneArmLength`) are plain actors that carry a cine camera; set one float per tick for a dolly or a crane move. — `CameraRig_Rail.h`, `CameraRig_Crane.h`.

### Inferences
- Where the project's effects sit today: collision at the spring arm (`ACPlayer.cpp:532`), lens and kick on the camera component (`:540`, `:620`), assist on the controller rotation (`:592`), focus on the camera's own `PostProcessSettings` with `PostProcessBlendWeight` (`:556-560`, `ACDirector.cpp:2082`), grade on an unbound volume (`ACDirector.cpp:2104-2137`). That is a sound split. The one improvement worth making at the architecture level is a single `UCameraModifier` subclass ("ACFilmModifier", `Priority` low number so it runs last) that owns shake, punch, run widen and the bars' ratio, so a story shot, the player's boom and the 141 lane's camera all get the same shake and lens treatment (today the lane has its own FOV punch at `ACCharge.cpp:1965-1968`).
- A camera that is not a spring arm (a story shot) is cleaner to drive by position and look-at each tick than by view-target blend, because a blend between two moving cameras produces a path nobody designed.

### Gaps
- No Epic page on camera modifier ordering was readable; ordering was read from the `Priority` comment (0 highest, 255 lowest).

---

## Nesky's "50 Camera Mistakes" and Eiserloh's shake talk: what I could and could not read

### Takeaway
I found no complete written text of either talk. The GDC page for the first lists categories only; two secondary summaries together give 31 of the 50 mistakes, with timestamps; a third source gives the shake rules with numbers. The Eiserloh slide PDF at the author's site could not be opened (a TLS handshake error from the fetch tool), so the shake numbers rest on secondary pages that cite it.

### Cited Findings: Nesky, 50 Game Camera Mistakes (GDC 2014), 31 items from an AI-generated summary of the video (secondary, with timestamps; flagged as partial by its own page)
Source for the whole list: [Video Highlight summary](https://videohighlight.com/v/C7307qRmlMI). The session's official description names the categories (disorientation, judging distance, broken line of sight, simulation sickness, being unhelpful) — [GDC Vault](https://gdcvault.com/play/1020460/50-Camera).
1. Camera breaks line of sight near side obstacles. Fix: move closer before the obstacle arrives; sphere checks.
2. Camera pushes away from obstacles while the player approaches them. Fix: honour player intent; whisker rays turn the camera away early; player control always wins.
3. Narrow columns treated as full obstacles. Fix: tag brief-occluders; sphere collision so the camera never hits them.
4. Camera swings sideways away from hills or dunes. Fix: rise over a slope using the surface normal.
5. Running at the camera backs it into a corner and breaks line of sight. Fix: a ray straight behind the camera detects the corner without swinging.
6. Near plane intersects the avatar near walls. Fix: keep space; make the avatar's collision radius wider than its visuals.
7. Distance changes when tilting up or down. Fix: constant distance at all angles.
8. Competing constraint forces cancel and satisfy nothing. Fix: group by degree of freedom and prioritise per axis.
9. Looking down feels claustrophobic. Fix: pull out a little.
10. Too little sky visible. Fix: widen the FOV toward bird's-eye.
11. Objects appear to grow or shrink with pitch if distance and FOV are not linked. Fix: link distance and FOV to pitch.
12. Camera cuts disorient. Fix: cutscenes, transition effects, safe placement, or interpolate the forward direction.
13. Cuts cause lasting loss of direction. Fix: recognisable landmarks.
14. Terrain at the avatar's feet not visible. Fix: show the immediate ground.
15. Camera stays still while the player runs, hiding the path. Fix: map movement direction to camera yaw.
16. Camera does not show cliffs ahead. Fix: downward rays adjust pitch.
17. Camera not level on slopes. Fix: keep it level.
18. Rule of thirds applied by rotating in place disorients. Fix: slide sideways, rotate around the avatar.
19. Landing spots not shown while flying. Fix: always show them.
20. Dynamic cameras struggle in closed, cluttered spaces. Fix: scripted hints.
21. Error arrows or radars used to guide exploring players. Fix: subtle camera tricks.
22. Rotating toward a nearby target disorients. Fix: pull to the side or back; rotate only for distant targets.
23. The avatar blocks the target the camera looks at. Fix: aim slightly aside.
24. Control taken away after being given. Fix: let the player override hints; delay hints after manual camera input.
25. No inverted-controls option.
26. Accidental controller tilt moves the camera. Fix: option to disable.
27. Players push sticks to the limit, giving overly fast camera motion. Fix: S-curve input; a slower precise option.
28. Camera drift pushes the avatar off screen. Fix: limit drift; aim slightly ahead.
29. Small FOV exaggerates tiny motions; zooming out makes motion feel slow. Fix: balance FOV against control precision.
30. Motion-sickness triggers: shake, bob, jump movement, fast transitions, abrupt stops at pitch limits. Fix: accessibility options, still camera while jumping, smoother transitions, slow before pitch limits, wider FOV.
31. Built only for one headset. Fix: alternatives; test with a diverse group including children.
- A second summary (a test-suite pull request that implements the talk) adds: pull in when a wall appears but use the arm only as a safety sphere (0.2 m in its test); interpolate distance and picture height together then derive FOV so the avatar's screen size changes in one direction only; ease the pitch limit (largest one-frame speed loss 12.4 percent at 30 fps vs 2.9 at 144 in its test); yaw priority list: player, then avoidance, then hint, then auto-follow; limit lag so the avatar stays within 1 m at 20 m/s; hold camera height through jumps; a 1.5 s delay before hints after player input (the talk says only "a little"). — [Pull request 70](https://github.com/nick-vas/Godot_TestSuite/pull/70)
- A third source quotes the line "Dynamic third-person cameras are the hardest to design." and lists, among the items I did not get from the first summary, "letting the near clipping plane intersect the avatar", "relying entirely on procedural camera behaviours", "excessive camera shake", and the last item, 50, "writing a general constraint solver"; it also states its own list has gaps. — [web search result summarising the talk's video page](https://www.youtube.com/watch?v=C7307qRmlMI) (I did not open the video).

### Inferences: which of the 31 apply to a fast duel, and which to a crowd
- **Duel in a small room (apply):** 1, 2, 5, 6, 8, 12, 13, 22, 23, 24, 28, 29, 30. The sharpest are 2 and 24 (never steal the player's yaw: the project's assist already waits 0.6 s after mouse input, `ACPlayer.cpp:570`), 6 (near plane and the avatar: the project hides the mesh under 60 or 75 cm, `ACPlayer.cpp:640`), 23 (he blocks the enemy: the 66 cm side offset, `ACTuning.cpp:65`, addresses it), 29 (78 degrees is a wide lens that makes small shake read small but makes motion read fast: tune `ac.Lens`), 30 (keep roll shake small).
- **Crowd (apply):** 8 (several attackers pull the camera in different directions: choose one priority list), 14 and 15 (the ground and the way out must read), 20 (cluttered space needs scripted hints, i.e. the story shots), 21 (avoid radars: use a screen-edge flash instead), 22, 27, 28, 30.
- **Not applicable here:** 4, 10, 16, 17, 19 (terrain flight and open-world items), 25 and 26 are settings items: an invert option is cheap (check `ACSettings.cpp` for one: not checked).
- Project status: item 24 (override) and 2 are respected by `CamAssist`; item 30 needs a "reduce shake" setting (grain, vignette, bloom and blur sliders exist at `ACSettings.cpp:219`, a shake slider does not: `ac.Kick` and `ac.Handheld` exist as console variables only, `ACTuning.cpp`, `ACPlayer.cpp:615`).

### Cited Findings: the trauma-based shake (Eiserloh, GDC 2016), from secondary pages that cite the slides
- Trauma is a 0 to 1 value that decays linearly; shake is trauma squared (or cubed); noise is smooth Perlin; per-axis yaw, pitch, roll, and offsets are max × shake × noise with different seeds; 2D uses translation and rotation, 3D rotation only, with a caution about VR; at trauma 0.3, 0.6, 0.9 the squared shake is about 3, 22 and 73 percent of the maximum **(this last sentence as reported by a search summary of the slides; I could not open the slides)**. — [slides (not openable)](http://www.mathforgameprogrammers.com/gdc2016/GDC2016_Eiserloh_Squirrel_JuicingYourCameras.pdf), [Godot pull request 39 summarising it](https://github.com/nick-vas/Godot_TestSuite/pull/39)
- Worked implementation numbers, from a tutorial based on the talk: `recoverySpeed` 1.5 (trauma decrement per second), `traumaExponent` 2, noise frequency 25 (input is time × frequency), default maximum translation 0.5 on each axis, default maximum angle 2 degrees on each axis, with the demo using 15, 15, 10 degrees; seeds `seed` to `seed+5` per channel. The author also notes translation can push the camera into nearby geometry in 3D and suggests rotation only. — [Roystan, camera shake](https://roystan.net/articles/camera-shake/)
- Frame-rate-independent smoothing: use `1 - exp(-rate × delta)` instead of a fixed per-frame lerp weight; the test shows a fixed 0.1 gives 95.76 at 30 fps and 99.82 at 60 where the exponential gives 99.33 at all of them. — [Pull request 39](https://github.com/nick-vas/Godot_TestSuite/pull/39)

### Inferences
- The project's kick (`ACPlayer.cpp:609-623`) already follows trauma-squared with linear decay. Compared to the published recipe: its decay is 6 per second (about 4 times faster than the tutorial's 1.5, so a hit is over in about 0.17 s, a punchy "impact" rather than a rumble), its oscillation is a sine (a regular buzz) not Perlin, and it has a single global amplitude (about 3.7 degrees of pitch at the cap). The improvement is small and cheap: replace the three sines by `FMath::PerlinNoise1D(RealT * 18 + seed)` per axis; keep the squared mapping and the 6 per second decay for blows; add a second, slower trauma (decay 1.2 per second, frequency 10 to 14 Hz) for explosions and the fire.
- Perlin versus random: the published recipes all sample smooth noise at a frequency; Epic's own `FPerlinNoiseShaker` has the same two controls (amplitude and frequency) per axis, so a Perlin pattern shake asset built in C++ is equivalent to the hand-rolled version and also gets blend in and blend out, play space and source attenuation for free.

### Gaps
- The talk's slides and the complete 50 mistakes could not be opened or found; 19 mistakes are unlisted.
- The "3, 22, 73 percent" figures come from a search summary of the slides, not from the slides.

---

## Framing theory

### Takeaway
Framing rules matter most for composed shots and for the free camera's automatic parts: put eyes on the upper third, give a looking subject room in front, keep headroom tight in close-ups, stage depth with a foreground edge, and tilt only when a story beat wants unease.

### Cited Findings
- Headroom is the space between the top of the head and the top of the frame; sources place the eyes about a third down from the top, or use headroom about the size of the forehead; tighter in close-ups, more in wides. Lead room is the open space the subject faces or moves into; more in front of a moving subject than behind. — [CCSF Video Production Handbook](https://human.libretexts.org/Courses/City_College_of_San_Francisco/Video_Production_Handbook_I/08:_Video_Aesthetics/8.05:_Video_Composition), [Wolfcrow](https://wolfcrow.com/the-three-important-composition-and-framing-conventions-in-cinematography/)
- Thirds divide the frame; a balanced default and a guideline, not a law. A dutch angle (tilted horizon) is associated with tension and disorientation. — same pages. I found no technical guidance on tilt angles; the numbers below are estimates.
- Nesky's talk warns that applying the rule of thirds by rotating in place disorients the player; slide the camera sideways instead. — [Video Highlight summary](https://videohighlight.com/v/C7307qRmlMI)

### Inferences (numbers are estimates)
- Composed shot, face: eyes at 0.33 of the picture height from the top of the visible (letterboxed) frame; the face looks into the larger side; subject centre at 0.33 or 0.67 horizontally. In code: with the bars as HUD rectangles (`ACHUD.cpp:753`), the visible frame is rows 11.5 to 88.5 percent of the render, so compute "upper third" in that crop, not in the full frame, or heads sit 11.5 percent too low.
- Two-shot of a duel: put the line between the fighters on the horizontal axis of the frame so each fighter has lead room toward the other; the 180-degree line is that line.
- Depth staging for composed shots: a dark foreground element in the nearest 20 percent of the frame (a door frame, a lamp, a shoulder: the project's exhibit shot already puts "his gun shoulder in the foreground", `ACPlayer.cpp:598-603`), a lit mid-ground subject, a lit or silhouetted background; shallow focus on the subject (already `ac.Focus`).
- Foreground occlusion is the cheapest way to make a camera feel hand-held and observing (a "record" camera is clean: nothing in front of it; the "cut" camera peers past things).
- Dutch angle: 3 to 8 degrees of roll only on one shot per scene, only on a moment of loss of control (the first blow landing, the fire starting); more than about 10 degrees reads as a mistake. Never during play (roll is the nausea channel). Applies through `FRotator::Roll` of the shot camera, or `ACameraActor` rotation.
- Headroom on the free camera: at the project's 190 cm arm and 16 cm lift (`ac.CamArm`, `ac.CamLift`) the player's head sits low in frame; his notes already moved the camera "a little higher and further back" for a story shot (`ACPlayer.cpp:598-603`).

### Gaps
- No primary cinematography text on tilt angles or on thirds in letterboxed frames was found.

---

## Lenses in depth

### Takeaway
Focal length only matters together with sensor size; perspective (how big near things look against far things) is set by camera distance, and focal length chooses how much of it you crop. In Unreal the project's cameras use horizontal FOV, so give every shot a focal length and filmback and convert.

### Cited Findings
- Sources agree that "compression" is a camera-distance effect; focal length changes the framing (a different slice of the same perspective), and moving the camera changes perspective. Crop factor changes the effective focal length (a 25 mm lens on a 2x sensor frames like 50 mm on full frame). Wide lenses up close make near things dominate. Aperture mainly affects blur. — [Wolfcrow](https://wolfcrow.com/how-to-use-the-focal-length-of-a-lens/), [Photography Life](https://photographylife.com/what-is-lens-compression), [Fstoppers](https://fstoppers.com/architecture/how-lens-compression-and-perspective-distortion-work-251737) (the last two disagree on whether "compression" is a real term; all agree on the distance explanation)
- Unreal: `Filmback.SensorWidth/Height` and `LensSettings` (focal length range, f-stop range, `SqueezeFactor`, `DiaphragmBladeCount`) are on the cine camera; "Current Aperture must fall within Min and Max FStop"; aperture does not change brightness. — [CineCameraComponent.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/CinematicCamera/Public/CineCameraComponent.h), [Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine)

### Inferences (my arithmetic: horizontal FOV = 2·atan(sensor width / (2 · focal length)))
| focal length | Super 35 sensor (24.89 mm wide) horizontal FOV | Full frame (36 mm wide) horizontal FOV |
|---|---|---|
| 24 mm | 54.8 degrees | 73.7 |
| 35 mm | 39.1 | 54.9 |
| 50 mm | 28.0 | 39.6 |
| 85 mm | 16.7 | 23.9 |
- Project values read in the Super 35 table: the night's walking lens 78 degrees is about 15 mm; the aim lens 55 is about 24 mm; the exhibit shot 38 is about 36 mm. So the free camera is already a very wide lens (about 15 mm) in rooms that are 3 to 4 m wide, which is why walls and floors sweep fast and the player's body distorts at the edges, and why "the camera at walls" is a problem: a wide lens needs a close camera to frame a face. A 62 to 68 degree free lens (about 19 to 21 mm S35) is a typical third-person compromise **[estimate]**; the lens is his to set (`ac.Lens`).
- What lens lengths say (craft convention): 24 mm and wider, involvement and unease up close (the night, the duel); 35 mm, "natural" observation; 50 mm, neutral; 85 mm and longer, isolation, intimacy of a face, voyeurism (the court's gallery shots, a face in the dark).
- Compression: to make a flat, stacked "record" image, stand far back and use a long lens (50 mm and up in the S35 table); to make a room feel deep and unsafe, stand near and use 24 mm.
- Distortion: a 78 degree horizontal FOV on a 16:9 view has noticeable edge stretch; the cheap fix is a narrower FOV plus a longer arm; the engine's `r.LensDistortion.Panini.*` variables (see verification) reduce edge stretch on wide shots at some cost; I did not read how they behave per view, so test before use.
- Anamorphic traits in Unreal (all post settings above): `DepthOfFieldSqueezeFactor` 1.3 to 2.0 (bokeh oval, tall), a horizontal flare streak is not a built-in feature of the standard lens flare (it is image-based with `LensFlareBokehShape`; a streak texture there is the approximate route), `DepthOfFieldPetzvalBokeh` for swirly edges, `DepthOfFieldBarrelRadius` and `BarrelLength` for cat's-eye bokeh near the corners, `SceneFringeIntensity` for fringing, and a 2.39:1 frame. Sensor width in the DoF settings must match the assumed filmback or the f-stop's strength changes.

### Gaps
- The default value of `DepthOfFieldSensorWidth` in 5.9 was not read, so the actual blur at `ac.Focus` 2.2 cannot be converted into a real-world look.

---

## Lighting for the camera

### Takeaway
A dark frame reads when each face has one clear motivated key, a small eye light, an edge of rim, and shadows that are subtracted (negative fill) rather than just unlit; the project already has the figure-only kicker and per-room lights, so the missing piece is per-shot control.

### Cited Findings
- Low-key lighting is tied to a high key-to-fill ratio; one guide gives about 8:1 as typical low-key and 2:1 as a softer start; negative fill is removing light (a black flag) to raise perceived contrast and restore modelling on a face; notation differs between sources (check which side is "1"). — [MasterClass](https://masterclass.com/articles/what-is-a-fill-light-learn-about-7-types-of-fill-lights-and-the-best-ways-to-use-a-fill-light-to-achieve-mood), [Artlist](https://artlist.io/blog/what-is-fill-light/), [How To Film School, key-to-fill](https://howtofilmschool.com/dictionary/key-to-fill-ratio/)
- The project uses candela units and a figure-only "kicker" on lighting channel 1 with no shadows (radius 460 by default). — `Scripts/make_sets.py:300-318`.
- A hundred skinned bodies cost 12 ms when ray traced and the hall's shadow pass overflowed with seven cube shadow maps; the project already limits shadow-casting lamps there. — `ACCharge.cpp:219`, `:367`.

### Inferences
- Three-point at night: key = the practical (lamp, window, fire) from 30 to 60 degrees to one side; fill = almost none (the room's bounce, 1:4 to 1:8 of the key **[estimate]**); rim/back = the moon or a window behind and above, cool; add a small eye light (a soft point near the lens, 1 to 2 stops below the key) so the eye shows a catch.
- Variants: the court record is high-key flat (2:1, top light, no rim): the opposite of the night. The roof duel: cold sky as the fill, a warm lamp as the key. The fire: the key is the flame, flickering with Perlin noise at 6 to 10 Hz and 20 to 35 percent amplitude, rim from the orange side.
- Negative fill in a renderer: reduce ambient and bounce near the face (a dark, light-blocking "flag" is an object that casts shadow only: a hidden-in-game mesh with `bCastHiddenShadow`, which the project already uses on the player mesh, `ACPlayer.cpp:650`), or lower `SkyLight` / lighting-channel intensity for the room.
- Keep a face readable at the fixed exposure: aim the face's lit side at 18 to 35 percent grey after the tonemapper (the middle of the curve), the shadow side at 3 to 6 percent **[estimate]**; a face at less than about 2 percent reads black on most laptop screens. Check frames at full size (the project's own rule).
- Practical motivation in code: every light a shot adds must sit next to something visible (a lamp mesh, a window) or be tagged to a lamp; unmotivated light is what makes a frame read as a game.

### Gaps
- I found no primary cinematography text with measured ratios for faces at night; the numbers are craft estimates.

---

## Colour science in Unreal, and the exposure method

### Takeaway
The pipeline is: scene-referred linear colour, then exposure, then (in linear) the colour-grade controls, then the tonemapper curve, then display. The project's "mid grey of 5" is an EV100 setting made by a locked min = max brightness; that is why things tuned at lower values vanish.

### Cited Findings
- Min equal to Max Brightness disables auto exposure; with "Extend default luminance range" the values are EV100; manual exposure is `1/(2^(EV100 + compensation))`; both auto algorithms map the measured average luminance to 18 percent grey; Exposure Compensation scales by 2^value. — [Epic, exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)
- The project sets min = max = 5 for the global look (`Scripts/make_sets.py` "Fixed exposure") with `ExtendDefaultLuminanceRange=True` (`Config/DefaultEngine.ini:7`).
- Local exposure splits luminance into a base layer and a detail layer and compresses the base; contrast values under 1 enable it; typical 0.6 to 1; it helps interiors with bright windows. — [Scene.h](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Engine/Scene.h), [Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine)
- Colour grading is done in scene-referred linear space, one HDR grade is meant to look right on HDR and LDR; a LUT is applied in LDR after tone mapping and does not translate to HDR; film defaults 0.88, 0.55, 0.26, 0, 0.04; white balance Temp and Tint; Blue Correction and Expand Gamut are for bright blues and saturated colours. — [Epic, colour grading](https://dev.epicgames.com/documentation/en-us/unreal-engine/color-grading-and-the-filmic-tonemapper-in-unreal-engine)
- `StandardACES` applies ACES 2.0 by default and ignores the film curve controls. — Scene.h.
- The film's ACES-based Filmic curve: slope steeper darkens, toe is the dark end, shoulder the bright end. — [Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine)

### Inferences
- Why EV100 5 behaves as it does: exposure scale = 2^-5 = 1/32 of a nominal 0 EV100 exposure; a surface that reflects a luminance of about 12.5 cd/m2 × ... [estimate: the standard calibration constant is about 12.5 for the reflected-light meter equation, so EV100 5 puts mid grey (18 percent) at roughly 12.5·2^5/100 ... I did not verify the constant in this engine]. Practical consequence, verified by the project's own rule: a light or glow must be set in candela or lux so a lit surface lands near mid grey at EV100 5; a rim or flare set at 1 to 4 (a brightness for an outdoor or a lower-EV scene) is 2^(5 - 1..4) times too weak. Use the exposure compensation scale to think: every 1 EV is a factor of 2.
- A fixed exposure means highlight handling comes from the tonemapper shoulder and from bloom, not from eye adaptation: so the film curve and bloom threshold are the only protection against blown lamps; local exposure with `LocalExposureHighlightContrastScale` about 0.85 and `LocalExposureShadowContrastScale` about 0.85 would pull a lamp and a dark face closer together without changing the average **[estimate]**; cost not measured (see the effects table).
- White balance is an author's tool in Unreal: set `WhiteTemp` to the key's temperature to neutralise it, then push the other way for the look. The project's reel grade already does this (court `WhiteTemp` 7300, fire 5800; `ACDirector.cpp:2117`, `:2132`); a higher number reads warmer in the engine's convention only if the interface meaning (`Temp`: higher is warmer) holds, as Epic's page says; the code comments say "cooler" for 7300, which contradicts that convention. **Check one frame: if the court reads warm, the sign is reversed.** (The settings slider comment at `ACSettings.cpp:806` says a lower white point makes a warmer picture, which agrees with the code, not with Epic's text. One of them is describing a different convention: test on screen.)
- LUT authoring: a LUT is a snapshot for LDR output, so author it last, from a graded neutral LUT image, and only if the HDR route is dropped; the project's in-engine wheels survive both. HDR output: the project's film curve and the exposure of 5 were tuned for an LDR display; I did not find any HDR output code in `Source/`; leave HDR off.
- A working colour space note: grading in linear means `ColorGain` multiplies light, so `ColorGainShadows` (0.94, 0.98, 1.07) at `ACDirector.cpp:2126` is a gentle blue push of the darks; a lift for shadow detail needs `ColorOffsetShadows` (small positive, e.g. 0.004 to 0.012 in the RGB channels, W 0) as Epic suggests.

### Gaps
- The calibration constant relating EV100 to the pixel value in this engine was not verified; do not use the numeric estimate above beyond the order of magnitude.
- No HDR output code was searched beyond a grep for the settings; not checked.

---

## Every post-process effect worth knowing, with its cost

### Takeaway
Group effects by what they cost: free at the tonemapper (grade, curve, vignette, grain, fringe), cheap in screen-space (bloom, flare, sharpen), medium (motion blur, DoF), and costly (FFT bloom, local exposure at high settings, large near-field DoF, scene captures).

### Cited Findings
- Costs the engine names: lens flare "Performance cost is radius x radius" (BokehSize); motion blur per-object size "smaller radii cause more draw calls"; DoF cost variables `r.DOF.Kernel.MaxBackgroundRadius`, `r.DOF.Kernel.MaxForegroundRadius`, `r.DOF.Scatter.MaxSpriteRatio`; diaphragm blades only simulated at Epic and Cinematic scalability, lower levels use circular bokeh of equal area; `BM_FFT` "too expensive for games". — [Epic post-process effects](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine), [Epic cinematic DoF](https://dev.epicgames.com/documentation/en-us/unreal-engine/cinematic-depth-of-field-in-unreal-engine), Scene.h.
- Quality console variables present in the engine source: `r.DepthOfFieldQuality`, `r.BloomQuality`, `r.LensFlareQuality`, `r.MotionBlurQuality`, `r.Tonemapper.Sharpen`, `r.EyeAdaptation.*`. — files under `Source/Runtime/Renderer/Private`.

### Inferences (timing numbers are not measured; rank is from the engine's own comments and general experience: **[estimate]**)
| effect | where | what it gives this film | cost class on a 4060 laptop |
|---|---|---|---|
| Film curve, colour wheels, white balance, saturation, LUT | Tonemapper pass | the reel looks; the court's flat record | free |
| Vignette, film grain, scene tint, fringe | Tonemapper pass | cinema texture; the project already uses grain 0.32, vignette 0.62 (`make_sets.py:1422-1423`) | free |
| Bloom (standard) | screen-space chain | lamps, fire, muzzle; present at 0.85 | cheap |
| Lens flare (image based) | after bloom | lamp streaks; keep `LensFlareBokehSize` small (cost grows with its square) | cheap to medium |
| Sharpen (`r.Tonemapper.Sharpen`, `Sharpen`) | tonemapper | counter softness from DLSS or TAA | cheap |
| Motion blur | velocity buffer | motion smear; the project defaults it off | medium; per-object size drives draw cost |
| Depth of field (circle, cinematic) | before tonemapper | face focus; already used | medium; rises with blur radius |
| Local exposure | before tonemapper | lamp-versus-shadow compression | medium, not measured |
| Bloom convolution (FFT) | custom kernel | a real lens bloom | high (the header says too expensive for games) |
| Scene capture (another view) | a second scene render | split-screen; see below | high: about one more scene pass |
| Post-process material | full-screen shader | B&W with red | cheap for a short material |
| Panini / lens distortion | `r.LensDistortion.Panini.*` | wide-lens edge control | low to medium, not measured |
- Cheap order of effect on look per millisecond for this film: grade and curve first, then grain and vignette, then standard bloom and a small flare, then DoF on composed shots only, then motion blur at 0.3 to 0.5 with a 48 target FPS, then a B&W material.
- Packaged builds differ from the editor ("what the editor shows is not what the package does", `CLAUDE.md`); measure on the RTX 4060 laptop with `stat unit` and `stat gpu` in a packaged run before adding more than two of the medium items.

### Gaps
- No measured millisecond costs; no 4060 numbers were found in any source.

---

## Slow motion and time remapping as camera language

### Takeaway
The game already uses hit-stop; the missing parts are ramps (ease in and out of slow motion) and pairing the slow with a camera and audio move, and giving the exact parry a stronger version than a plain hit.

### Cited Findings
- Hit stop is a brief freeze on impact; light hits about 2 to 4 frames, medium 5 to 8 (one guide; frame counts differ by source); scaling the freeze with hit quality makes it a skill signal (a perfect parry gets more than a block); a research paper on impact feel found that hit stop, sound coherence and camera control were the features most likely to influence perceived impact; use an unscaled timer so the freeze itself is not slowed. — [DEV Community, Godot hit stop and shake](https://dev.to/saltmire/godot-4-screen-shake-and-hit-stop-in-one-script-11eh), [University of Washington paper (PDF)](https://faculty.washington.edu/zkwen/articles/lin22features.pdf), [uhiyama-lab primer](https://uhiyama-lab.com/en/notes/unity/unity-game-feel-hit-feedback/)
- The project has `Combat->Hitstop(seconds)`: 0.03 to 0.09 on blows (`ACPlayer.cpp:1048-1055`), 0.07 on a clash (`ACCharge.cpp:1102`), a charge-lane value 0.085 scaled by kind and chain (`ACCharge.cpp:1178-1192`), 0.5 at a story beat (`ACDirector.cpp:3080`), and the film's clock "runs at the base game speed, never at hitstop speed" (`ACDirector.cpp:2320`).
- I found no film-side text on speed ramps in this search.

### Inferences
- Film practice (craft convention): a ramp (full speed to 20 to 30 percent over 0.15 s, hold 0.3 to 0.6 s, back over 0.25 s) reads as "the moment that matters"; a freeze reads as a punch; a constant slow-motion for long reads as a music video. In Unreal: `UGameplayStatics::SetGlobalTimeDilation` (the engine's global dilation, `WorldSettings` time dilation) with `FMath::FInterpTo` over real time, restoring it in a `Tick` that uses unscaled delta (the project already reads `FApp::GetDeltaTime()` as real time for camera effects, `ACPlayer.cpp:526`, `:608`).
- Pair with: a camera punch-in of 4 to 6 degrees (already `ac.Punch`) held through the slow, audio low-pass at 600 to 1200 Hz and pitch -2 to -4 semitones **[estimate]**, motion blur target FPS lowered during the slow (blur is per-frame so it already scales), shake zero during the hold then one decisive kick on release.
- Time remap as camera language in the theme: the court's "record" replays an event in slow motion and flat, the night plays it at speed; a rewind (reverse slow) at the court-to-night boundary would say "director's cut" with no new assets.

### Gaps
- No primary source on film speed ramps was found; the numbers are estimates.

---

## Split screen and picture-in-picture (two cuts of one scene)

### Takeaway
Showing the court's version and the night's version of the same moment side by side is the most on-theme device available, and it costs about one extra scene render per view; use a scene capture into a render target drawn by the HUD, at reduced resolution, during one story beat only.

### Cited Findings
- Forum reports agree that a scene capture that captures every frame roughly adds another scene render; a small render target helps but is not the whole story (a fixed per-capture overhead); disabling post-process and lighting features in the capture reduces cost; occasional 40 to 50 ms spikes were reported with a tiny target on 5.5 with capture every frame; capturing on a timer (every 0.1 to 0.2 s) is the usual way to cut cost; measure with the GPU profiler. These are community reports, not Epic guidance. — [Epic forum: overhead](https://forums.unrealengine.com/t/scene-capture-2d-overhead-vs-ordinary-rendering/759741), [Epic forum: spikes](https://forums.unrealengine.com/t/scenecapture2d-causes-random-frame-spikes-even-with-a-64x64-target/2735390), [uhiyama-lab, render target feeds](https://uhiyama-lab.com/en/notes/ue/render-target-minimap-camera/)
- `FMinimalViewInfo` has `AsymmetricCropFraction`, `CropFraction`, `OffCenterProjectionOffset`: engine-side tools for cropping a view. — CameraTypes.h.

### Inferences
- Two ways: (a) true split screen with two local players (`ULocalPlayer`) renders two full views at half size each; cost roughly one more scene render at half the pixels; viewports are set by game viewport client split settings; needs a second player controller and view target. (b) A `USceneCaptureComponent2D` on a second camera drawing to a `UTextureRenderTarget2D` shown in the HUD with `DrawTexture` (the project's HUD already draws rectangles, `ACHUD.cpp:753`); (b) is simpler and keeps one player. For (b): `CaptureSource = SCS_FinalColorLDR`, `bCaptureEveryFrame = false`, call `CaptureScene()` from `Tick` at 30 Hz, render target 960×540, `ShowFlags` off for volumetric fog, motion blur and bloom if allowed, FOV and post-process taken from the other camera.
- The scene the court shows (its "cut") and the night play the same space: two cameras on the same moment would require the two versions to run at once; the practical version is a pre-staged beat: the court's flat 4:3 pillar-boxed record in the left half (cool grade, locked off) and the night's shot in the right half (warm, hand-held), with the bars animating in and a thin divider line.
- Budget: the packaged run is at risk first on the roof (volumetric fog and ray traced scene); use (b) in the court or a quiet interior only, and measure with `stat gpu`.

### Gaps
- No Epic page on scene capture cost was found; all numbers are anecdotal.

---

## Photo-mode style capture for a trailer

### Takeaway
The video is a submission deliverable (30 to 60 s, play in the first 5 s, 1920×1080 or more); a code-driven free camera along a spline, a locked lens kit and the engine's high-resolution screenshot command give clean frames without Sequencer.

### Cited Findings
- The checklist requires the video (30 to 60 s at 1920×1080 or more, with play in the first 5 s). — `D:/code/UnrealGameJam/CLAUDE.md`.
- Cine rigs (rail, crane) are plain actors that move a cine camera by one float. — `CameraRig_Rail.h`, `CameraRig_Crane.h`.
- `HighResShot` as a console command and `r.ScreenPercentage` exist in the engine; I did not read their source in this pass **[engine knowledge, not verified here]**.

### Inferences
- A trailer camera mode: pause or slow the game (`SetGlobalTimeDilation 0.05`), possess a `ACineCameraActor` with a 35 mm lens, f/2.0, tracked focus on a chosen actor, move it on an `ACameraRig_Rail` by input; hide the HUD (the project has a hold flag, `Director->OwnsCamera()` and `bBars` in `ACHUD.cpp:745-746`); capture with `HighResShot 2` or with the recorded video of a fixed-step run (`-benchmark -fps=60 -dumpmovie` style options exist in the engine **[unverified]**).
- Frame the same shots a judge would scan for: the court's flat shot, a fight's parry punch-in, the roof, the fire; each 1.5 to 3 s; a cut on the sound of a blow; end on the end card.
- Because the human plays the build, the trailer takes no review time if it is cut from a recorded real play with a free camera on replay data; there is no replay system in the project (not searched), so the cheaper route is a screen capture of play plus 3 to 4 composed shots.

### Gaps
- Did not verify the movie-dump command-line options and did not search `tools/` for an existing capture script.

---

## The camera in a crowd fight

### Takeaway
A crowd brawl needs a camera that rises and widens with the number of live threats, keeps the next committing attacker in frame, and shows where an off-screen attacker is; the colour (grey with red) is a readability tool as much as a look.

### Cited Findings
- The hall uses its own arm via `ac.ChargeArm`-style override ("the camera's arm in the hall, cm (the other fights use ac.CamArm)"). — `ACCharge.cpp:54`.
- The hall's bodies are lit by a figure-only arrangement and animated only when rendered (`OnlyTickPoseWhenRendered`). — `ACCharge.cpp:367-376`.
- Nesky's list items on cluttered spaces (20), competing constraint forces (8) and "avoid radars" (21) apply. — [Video Highlight summary](https://videohighlight.com/v/C7307qRmlMI)
- Game Developer's article: Batman Arkham Asylum centres and zooms out in combat and while sprinting. — [Game Developer](https://www.gamedeveloper.com/design/third-person-camera-view-in-games-a-record-of-the-most-common-problems-in-modern-games-solutions-taken-from-new-and-retro-games)

### Inferences (numbers are estimates)
- Arm and height by crowd density: `Arm = Base + 25 cm × min(LiveThreatsWithin6m, 6)`; lift +4 cm per threat; pitch down 3 degrees per threat to a maximum of 12; FOV +1.5 degrees per threat to +8; smooth with an 0.5 s time constant so the change is felt as breathing, not as a jump.
- Priority list for yaw (Nesky): player's mouse always; then assist toward the nearest committing attacker (exists: `ACPlayer.cpp:567-595`); then a gentle drift toward the centre of mass of the crowd's threat when the mouse has been idle 1.5 s.
- Off-screen attacker cue: when an enemy that is telling (`IsTelling()`, the existing flag used at `ACPlayer.cpp:577`) is outside the horizontal FOV, draw a red edge notch on that side of the screen and add a small directional rumble (the pad rumble exists, `ACPlayer.cpp:818`). This avoids the radar the talk warns about.
- Black and white with red: make the blood the only chroma; keep attacker silhouettes light against a dark floor (value contrast), because desaturation removes hue separation between bodies; the first-pass mask in action 6 serves.
- Shake in a crowd: use the quick trauma for blows and no continuous shake; a hall of a hundred bodies is already busy motion.

### Gaps
- I did not read the hall's camera code beyond `ACCharge.cpp:54`; whether it already scales the arm with crowd density is not checked.

---

# LARGER PIECES

This section replaces "Not for this jam". Each item has: what it is, why it scores, a full how-to in the project's terms, cost in days (my estimate, doubled as the project's rules require), risk, and where it conflicts with the ruling that the player keeps the camera ("the camera and controls are taken only at a major story beat", `CLAUDE.md`).

### L1. A data-driven shot grammar for composed shots (about 2 to 3 days)
- What: replace "a camera actor placed by `make_sets.py` and cut to by tag" with a shot description evaluated at run time.
- How: a `USTRUCT FACShotSpec { FName Subject; FName Partner; EShotSize Size (Wide, Medium, CloseUp, ExtremeCloseUp, OverShoulder, TwoShot, Insert); float AngleDegrees (from the 180-degree line); float HeightCm; float LensS35mm; float FStop; FName FocusRule; FLinearColor KeyTint; float KeyCandela; EReel Reel; float AspectRatio; float HoldMin; float HoldMax; bool bHandheld; }`. A function `ComposeShot(Spec)` computes the camera location from the subject's position and facing (distance from the size: a head-and-shoulders close-up at a given lens has distance = subject height / (2·tan(vFOV/2)) × fill fraction), keeps it on the side of the axis stored for the scene, places it, sets its FOV from the lens table above, spawns or reuses a key and eye light at the right offsets, sets the grade (existing `ApplyReelGrade`), and calls the existing `Cut()`. `Cut()` gains the checks: angle versus the previous shot of the same subject at least 30 degrees or focal ratio at least 1.5 (axial cuts allowed with a flag), no axis crossing without a flagged reversal, minimum hold times.
- Why: it turns every shot into data the human can tweak with console variables, ends "shots that came out nearly black" by tying a light to every shot, and puts the 30- and 180-degree rules in one place. Lifts Visuals, Theme, Level design and progression.
- Status: ABSENT (`ACDirector.cpp:927-959`).
- Risk: medium (the director is the biggest file, `ACDirector.cpp` has 3,000-plus lines). Time-box 3 days; fallback is to keep fixed shots and add only the light and the checks.
- Conflict: none (story shots only).

### L2. A two-fighter framing camera for duels (about 1.5 to 2 days)
- What: automatic framing of the player and the opponent in the free camera, as a bias on top of his own yaw.
- How: each tick for a fight, compute `Pivot = Lerp(PlayerHead, OpponentChest, 0.4)`; separation `d`; target arm `= Base + 0.35·d` clamped by the room-box sweep; target pitch `= BasePitch + (d<250 ? 8 : 0)`; target FOV `= BaseFOV + 8·saturate((d-300)/600)`; apply yaw only as a bias: `DesiredYawBias = clamp(angle to opponent, ±25) · (1 - saturate(MouseIdleSeconds/0.6))` and rate-limit to 45 degrees a second, as the existing assist does (`ACPlayer.cpp:591`). Put it in the same function as the assist so the two never fight, behind `ac.FrameDuel` 0 to 1. Put the near-plane and mesh-hiding logic after it (`ACPlayer.cpp:629-655`).
- Why: duels in a cramped bedroom are the weakest framing; Nesky items 2, 8, 23 and 28.
- Status: PARTLY (assist only).
- Risk: medium (feel is the human's; expose every number as `ac.*`).
- Conflict: the yaw bias is the only part that touches the ruling; keep it to the existing 0.6 s mouse-idle gate, or skip the yaw part and only drive arm, pitch and FOV, which the player does not control directly.

### L3. Room-aware collision v2 (about 1 to 1.5 days)
- What: a camera that cannot leave the walls and does not snap.
- How: (a) when the map is built, record each room's AABB (or oriented box) in a subsystem (`UACCombatSubsystem` already stores wall data, `FACTS.md:197-202`); (b) own the final position: compute the desired position, sweep a sphere (radius 18, `ac.CamProbe`) from the pivot, use the hit as the limit, then clamp to the room box shrunk by 25 cm; (c) pull in instantly, ease out with a critically damped spring (time constant 0.4 to 0.7 s) because the stock arm returns in one frame (`SpringArmComponent.cpp:227-230`); (d) three whisker rays at ±35 degrees and straight behind (Nesky 2, 5) bias the yaw by up to 25 degrees only while the mouse is idle; (e) fade or dither occluders that sit on the line from pivot to camera inside the near 1.5 m (a material parameter on the prop; the engine plugin has an `OcclusionMaterialCameraNode` for this idea); (f) hide the player's mesh under 60 cm (exists).
- How, with less code: use `USpringArmComponent` unchanged and add the ease-out by overriding `BlendLocations` in a subclass (`virtual FVector BlendLocations(...)` is the engine hook: it returns the hit location when blocked, else the desired one). A subclass `UACBoomComponent` that returns `bHit ? Hit : FMath::VInterpTo(Previous, Desired, DeltaTime, 1/Tau)` limited so it never moves beyond the hit: that is about 20 lines.
- Status: PARTLY; Risk: low to medium. Lifts Gameplay, Visuals, Level design.
- Conflict: none (the player's yaw is untouched).

### L4. "Two cuts of one scene": split screen or picture-in-picture (about 2 to 3 days)
- What and how: see "Split screen and picture-in-picture" above: a `USceneCaptureComponent2D` plus a `UTextureRenderTarget2D` drawn by `AACHUD` (`ACHUD.cpp` already draws rectangles and text), or true local split screen.
- Add: an animated divider that wipes across at the cut (a 0.4 s wipe with `FMath::InterpEaseInOut`), the record side letterboxed 4:3 and cool (`ColorSaturation` 0.8, `WhiteTemp` toward cool), the night side 2.39:1 and warm; during the beat the bars animation and the audio crossfade from one side's ambience to the other.
- Why: it is the clearest picture of "Director's Cut" the game can show, and it is cheap in assets. Lifts Theme, Ambition and innovation, Visuals.
- Cost control: capture at 30 Hz at 960×540, one beat only, disable bloom, motion blur, volumetric fog in the capture's `ShowFlags`; measure `stat gpu` packaged.
- Risk: medium to high (cost on the 4060; the preview engine's capture path; HUD draw order). Time-box 3 days; fallback: two sequential shots of the same moment cut on action (a match cut), which needs no capture.
- Conflict: none (a story beat).

### L5. Black and white with red kept, full pipeline (about 1 day)
- What: robust selective colour for the hall and any other reel.
- How: (1) a post-process material (`MaterialDomain = PostProcess`, `BlendableLocation = BL_BeforeTonemapping`, input `SceneTexture:PostProcessInput0`) built by the Python builder; (2) the mask: `redness = saturate((R - max(G,B)) / max(R, 1e-3))`, then `mask = smoothstep(Lo, Hi, redness) × saturate(R × Gate)`; parameters `Lo` 0.45, `Hi` 0.70, `Gate` 40 **[estimates, to expose as parameters]**; (3) luma from linear `dot(RGB, (0.2126, 0.7152, 0.0722))` (the material Desaturation node is documented by forum threads to shift luminance, so avoid it); (4) add a `ContrastCurve` parameter so the grey carries the picture; (5) an `Amount` scalar driven by a `UMaterialInstanceDynamic` held in `FPostProcessSettings::WeightedBlendables` of the reel's volume (the project already owns an unbound reel volume, `ACDirector.cpp:2104-2137`); (6) for a prop that must stay red even when it is not red enough (skin, cloth), write custom stencil on that mesh (`SetRenderCustomDepth(true)`, `SetCustomDepthStencilValue(1)`, project setting "Custom Depth-Stencil Pass" Enabled with Stencil) and OR the stencil into the mask; blood from Niagara or decals will not write stencil, which is why the colour mask is the main route.
- Staging notes (convention): red area under about 10 percent of the frame, everything else neutral (check skin: the mask threshold must clear skin redness, `Lo` above skin's R/(max) ratio), blood deep and glossy, set dressing value-separated because hue is gone.
- Why: Visuals and Theme (the record is colourless, the cut has one colour).
- Status: ABSENT by search; the hall's own look may exist in materials (not verified).
- Risk: medium; verify in a packaged run (custom stencil needs a project setting and costs a pass).
- Conflict: none.

### L6. Cine camera lens kit for composed shots (about 0.5 to 1 day)
- What: use `ACineCameraActor` for story shots instead of `ACameraActor`.
- How: in `make_sets.py` `shot()` (`:347-355`) spawn `unreal.CineCameraActor`; set `filmback` to a Super 35 preset, `current_focal_length` from the lens table, `current_aperture`, `lens_settings.squeeze_factor` 1.0 for the record and 1.33 to 2.0 for the cut, `lens_settings.diaphragm_blade_count` 7, `focus_settings` tracking (`focus_method = TRACKING`) onto a named actor with `focus_smoothing_interp_speed` ~8; then `TickFocus` (`ACDirector.cpp:2032-2083`) can retire its manual `DepthOfFieldFocalDistance` writes. The existing `Cast<ACameraActor>` at `ACDirector.cpp:2035` still works because `ACineCameraActor` derives from it.
- Why: physically coherent depth of field (the same f-stop gives the same look across lenses), anamorphic bokeh from `SqueezeFactor`, no DoF sensor-width guess. Lifts Visuals.
- Risk: low, but `make_sets.py` is driver-owned and every shot value must be re-expressed in focal length; use the table above to convert (78 degrees about 15 mm S35).
- Conflict: none.

### L7. The crowd-fight camera (about 1.5 days)
- See "The camera in a crowd fight". Implementation in the hall's camera code (`ACCharge.cpp:54` region): `ThreatCount` each 0.25 s from the existing enemy iteration (as `ACPlayer.cpp:574`), the arm, lift, pitch and FOV formulas above, an off-screen edge cue in `ACHUD.cpp` (a red notch at `H*0.5` on the left or right edge with 0.3 s fade), rumble through the existing pad call. Add `ac.HallCam` as one master scale. Status ABSENT. Risk medium (it is the 141 lane's file: add the code in a new file with a one-line hook, as the lane rule says). Conflict: the yaw drift toward the crowd centre is a bias like L2's; keep it gated by mouse idle time.

### L8. Time remapping as camera language (about 0.5 to 1 day)
- How: a small `FACTimeRamp { float Target; float In; float Hold; float Out; }` driven from real time; `SetGlobalTimeDilation` each tick; triggers: exact parry (the existing `PunchAmount = 1` site, `ACPlayer.cpp:1335`), a bullet cut, the last enemy of a fight, the end of the knife duel. Audio: a low-pass and pitch down through the existing sound bank's gain path. Camera: hold `ac.Punch` through the ramp; zero shake in the hold, one big kick at release. Exposed as `ac.Ramp 0..1`.
- Why: Fun, Audio, Visuals; hit stop already proves the pipeline.
- Risk: low to medium (the film's clock has to ignore dilation: it already uses the base game speed, `ACDirector.cpp:2320`, check each beat timer).
- Conflict: none (the player keeps control during slow motion; do not take input).

### L9. Trailer and photo-mode capture (about 1 day)
- See "Photo-mode style capture". Deliverables: a free camera mode behind a console command with a cine camera, rail and crane rigs, HUD hidden, time dilation 0.05, `HighResShot 2` for stills, and a list of 8 to 10 planned shots for the video. Cost control: the human submits the video; the build must not need extra software (STOP rule 7), so the capture tools are editor-only and excluded from the package by `#if WITH_EDITOR`.
- Conflict: none.

### L10. Move the player's camera onto the Gameplay Cameras plugin (about 3 to 5 days; I do not recommend it for this jam)
- What it is: the plugin in the installed engine (`Plugins/Cameras/GameplayCameras`) replaces the spring arm with a node graph: a camera asset holds rigs; rigs are node lists (boom arm, offset, dampen position and rotation, FOV, lens parameters, filmback, post process, collision push with separate push and pull interpolators, framing zones, shakes, input accumulators); a director (single, priority queue, state tree) picks the active rig; transitions between rigs are blend nodes; `UGameplayCamerasPlayerCameraManager` runs it.
- How in C++ only: set the project's player camera manager class to `AGameplayCamerasPlayerCameraManager`-derived (`UGameplayCamerasPlayerCameraManager` is the type in the header), add a `UGameplayCameraComponent` to the pawn with a `CameraReference`, and activate with the component's activate mode (`Push`, `InsertOrPush`). Camera assets and rigs are data assets authored in the editor's camera asset editor; building them from C++ at run time is possible in principle (they are `UObject` graphs) but I found no documentation for it.
- Why it ranks last: the engine is a preview ("unstable by Epic's own description", `docs/FACTS.md`), the plugin is new, the assets are editor-authored (the human's rule is no Blueprint assets, and camera assets are another kind of asset to build, review and merge), and every behaviour above can be had in code with less risk (L2, L3).
- What to borrow without adopting: the push and pull interpolators (separate speeds), the safe-position idea (the sweep starts at a pivot that is always inside the room), and the framing zones (margins in screen percent).
- Conflict: the plugin's input accumulator and auto-rotate nodes would take over yaw; do not enable them.

### L11. Sequencer (about 2 to 4 days to adopt; recommended against for this jam)
- What it would give: tracks for cameras, lights, post-process and audio on one timeline; authoring cuts by dragging; a Movie Render Queue for the trailer.
- What it would cost here: the project's rule "no Sequencer" and its model (a story as beats in `ACDirector`, one map built by a script, nothing hand-placed); every shot would become a level-sequence asset (binary, not mergeable, so two writers lose one's work: `CLAUDE.md` "Assets do not merge"); and the editor's sequence player in a Shipping build has to be tested on this preview engine.
- If it were done: create `ULevelSequence` assets by Python (`unreal.LevelSequence`), add a camera cut track, bind `ACineCameraActor`s, play with `ALevelSequenceActor::GetSequencePlayer()->Play()` from the director on a beat; compare with L1, which gives the same authoring in data and keeps cuts in code.
- Conflict with the ruling: Sequencer cutscenes take the camera by definition; allowed only at a major story beat.

### L12. Camera rigs from code: rail and crane moves (about 0.5 to 1 day)
- How: spawn `ACameraRig_Rail` with a `USplineComponent` of 3 to 6 points (`GetRailSplineComponent()`), attach an `ACineCameraActor` to the rig's mount, then each tick set `CurrentPositionOnRail` (0 to 1) with an ease; `ACameraRig_Crane` takes `CranePitch`, `CraneYaw`, `CraneArmLength`; `bLockOrientationToRail` and `bLockMountPitch/Yaw` keep the camera pointing as needed; point the camera at a subject through the cine camera's look-at tracking or by `SetActorRotation` each tick.
- Use: a slow push on the judge, a crane up from the courtroom floor to the gallery at the verdict, a dolly across the kitchen table; each 3 to 6 s, with `VTBlend_EaseInOut` for entry.
- Status: ABSENT. Risk: low. Conflict: story beats only.

### L13. Lock-on (about 1 to 1.5 days; conflicts with the ruling)
- How: a target selection (the nearest `IsTelling()` enemy within the view cone); while held, the control rotation yaw is driven toward the target with a critically damped rotation (0.12 s) and pitch toward the chest; breaks on distance over 8 m or a flick of the mouse above a threshold (so the player's yaw always wins: Nesky 2 and 24); a ring marker drawn by the HUD; the camera pivot shifts toward the target by 0.3 of the separation.
- Why: classic for fast duels. Lifts Gameplay.
- Conflict: yes, directly. The ruling is that the camera is the player's. The project's existing soft assist (`ACPlayer.cpp:567-595`) is the compliant version: only when the mouse is idle for 0.6 s. If lock-on is added it must be opt-in (a held button) and breakable by mouse movement; state the cost to the human as the rules ask.
- Status: ABSENT (assist only). Recommend against a hard lock.

### L14. An auto-director that picks cameras during play (about 3 to 5 days; conflicts with the ruling)
- How: a scoring function over candidate camera positions (a ring around the pivot at several heights and radii, plus authored fixed cameras per room): score = visibility of both fighters (ray tests), distance fit, angle from the axis (30-degree and 180-degree rules), occlusion, change penalty; switch only when the best score exceeds the current by a margin and the current shot has lasted its minimum (1.5 to 3 s); cut on a blow or a parry.
- Why: cinematic fights (like a film's fight scenes) and no need for the player to manage the camera. Lifts Visuals, Ambition.
- Conflict: yes. "The camera is taken only at a major story beat" and "no cut-aways in play" were the human's rulings on Nov 12. This cannot be the default. As an opt-in "film mode" or for replays and the trailer (L9), it does not conflict.
- Risk: high (disorientation, Nesky 12 and 13; fights are the judged core).

---

## Gaps and what I could not source in the second pass
- The Eiserloh shake slides and the full list of Nesky's 50 mistakes could not be opened or found: 31 mistakes are listed (secondary AI summary); 19 are missing; the "3, 22, 73 percent" slide numbers are second-hand.
- No primary page for Gameplay Cameras or Camera Shakes (the Epic pages returned only tables of contents); the headers were the source.
- No measured millisecond costs for any effect on a 4060; the cost table is ranking by the engine's own comments, marked as estimates.
- The white-balance sign convention conflicts between Epic's page (higher Temp is warmer) and the project's comments (`ACDirector.cpp` court 7300 as cooler; `ACSettings.cpp:806` lower is warmer): test one frame on screen.
- The EV100 calibration constant for this engine's exposure was not verified.
- Cinematography numbers (lighting ratios, dutch angles, shot lengths, lens meanings) are craft convention from teaching pages or my own estimate; no American Cinematographer article or textbook was available to the fetch tool, and the StudioBinder pages tried returned not found.
- Not checked in the project: audio cut timing (`ACSoundBank.cpp`), the hall's own black-and-white look, any settings entry for shake or invert, any capture tooling in `tools/`, the shot values placed by `make_sets.py`.



## Pass 2 addendum A: the full fifty camera mistakes (found late in pass 2; supersedes the "31 of 50" list above)

### Takeaway
A complete numbered list exists as an English-language translation of the talk (two parts, #1 to #25 and #26 to #50). It is a secondary source (a translation by a third party, titles paraphrased), but it is complete and its items match the 31 I had from the AI summary. Applicability to a fast duel (D) and the crowd (C) is marked per item.

### Cited Findings
Sources: [part 1, items 1 to 25](https://habr.com/en/post/272401) and [part 2, items 26 to 50](https://habr.com/en/articles/272825/); items 1 to 16 cross-checked against [a second blog write-up](https://matellion.blogspot.com/2016/08/50-common-game-camera-mistakes-and-how.html); the talk itself is [on the GDC Vault](https://gdcvault.com/play/1020460/50-Camera). Marks: D = applies to a duel in a small room, C = applies to the crowd brawl, S = a settings or accessibility item, "-" = open-world or flight item that does not apply.
1. Using a dynamic camera unnecessarily (fixed or first-person is fine where it suffices). D: the court and story shots are fixed on purpose.
2. A camera unsuited to the level design (design both together). D C: the bedroom and the hall.
3. Storing camera state as global coordinates and quaternions (store distance and offsets from the avatar, Euler angles as inputs). D: the spring arm plus control rotation already does this.
4. A distance that lets line of sight break easily (keep the camera close). D C: `ac.CamArm` 190.
5. Obstacles blocking the view from the sides (several rays from avatar to camera, move early not snap). D C: whiskers are absent in the project.
6. Pushing the camera away when the player steers into an obstacle (player input wins; slowly bring the camera closer). D C.
7. Letting the player move the camera inside an obstacle (sphere collider). D C: done by the arm (probe 18).
8. Competing forces on the camera (group by degree of freedom, prioritise; player input first). D C: needed once assist, framing and collision all move yaw.
9. Narrow obstacles break the view (separate occluders from non-occluders). D: low furniture is already passable (`docs/FACTS.md:197-202`).
10. Obstacles intersecting the camera (sphere collider, push away). D C.
11. Hills treated as obstacles to walk around (rise over, use normals). - (low furniture is the room version).
12. No sideways move when an obstacle is behind the camera (ray backwards, pull toward the avatar). D C: his back to a wall.
13. Near clip plane cuts through the avatar (keep the collider larger than the visuals). D: the project hides the mesh under 60 or 75 cm (`ACPlayer.cpp:640`).
14. Same distance at every pitch (adjust by pitch, smooth and early). D.
15. Same FOV when looking at the sky (widen with pitch). -
16. Pitch, distance and FOV changed independently (derive distance and FOV from pitch; extra rules as offsets). D C: the project changes arm and lens separately in the aim blend (`ACPlayer.cpp:528-541`).
17. Frame cuts when the character passes a passable obstacle (a hard cut is sometimes the only option). -
18. Controls unchanged through hard cuts (hide the cut, place the player safely, interpolate the forward direction). D C: `CutToPlayer` (`ACDirector.cpp:961-991`); check the control rotation matches the shot heading at the cut.
19. Lost sense of direction after a cut (distinctive landmarks). D C.
20. Breaking the 180-degree rule (avoid 180-degree changes; show orienting information after cutscenes; slowly move into gameplay position). D C: matters at every story-shot-to-play cut; absent as a check.
21. Focusing only on the avatar (keep the ground, horizon and others in view). C.
22. Relying entirely on the player to steer the camera (anticipate what the player needs). C: the assist.
23. Not changing yaw when the player runs (steer yaw by actual velocity). - here.
24. Hindering distance estimation (depth cues in the display plane). D: floor cues help judge reach.
25. Camera stays level at a cliff edge (downward ray). - (the roof's parapet is handled by stopping him, `ACPlayer.cpp:103-104`).
26. Camera angle fixed while running uphill or downhill. -
27. Rule of thirds applied by rolling the camera (shift sideways and recentre when the stick moves). D.
28. Same camera logic for ground and air (tilt to show the landing). -
29. Relying only on procedural behaviour (add designer-scripted hints, especially in confined spaces). D C: the story shots and the exhibit shot are such hints.
30. Letting the player get lost (subtle camera cues, not arrows or a minimap). C: an off-screen threat cue instead of a radar.
31. Turning the camera toward nearby targets causes constant rotation (slide sideways or back so the target enters the view). D C: the assist turns up to 45 degrees a second (`ACPlayer.cpp:591`) and does nothing inside 150 cm (`:577`), which matches this advice.
32. For distant targets simply rotate. C.
33. The avatar blocks targets ahead (shift sideways or tilt down). D C: the 66 cm shoulder offset (`ACTuning.cpp:65`).
34. Giving camera control and then taking it away (keep control during hints). D C: the ruling.
35. Applying a hint right after the player rotates (delay). D C: the assist waits 0.6 s after mouse input (`ACPlayer.cpp:570`).
36. Preventing experienced players from exploring (disable a hint once it has pointed to the goal). -
37. No inverted camera option. S.
38. Accidental tilt-control input. S (no tilt controls here).
39. Linear input response (S-curve for fine aiming). D C S: not checked in `ACPlayerController.cpp`.
40. Camera lag so far that the avatar leaves the screen (limit drift; lead in the movement direction). D C: lag 9 (`ACTuning.cpp:79`); the stock arm's `CameraLagMaxDistance` default is 0 (unlimited), so set it (80 to 120 cm is my estimate).
41. Narrow field of view exaggerates motion (wider FOV; a FOV setting for the sick). D C S: the project is wide (78); a FOV setting is not checked in `ACSettings.cpp`.
42. Rapid FOV changes for aiming or speed effects cause nausea. D C S: the punch (6 degrees in at once, out over 0.35 s) is the abrupt one; keep it modest and offer `ac.Punch 0` in the settings.
43. Full-intensity shake for all players (settings for amplitude and duration). D C S: `ac.Kick` and `ac.Handheld` exist only as console variables.
44. Shaking the camera while the character walks (make it optional). D S: the breathing is slow and tiny (0.1 to 0.3 degrees at 0.23 to 0.31 Hz) but runs while walking; expose it.
45. Moving the camera vertically with every jump. - (no jump found in the code read).
46. Snapping the camera quickly to a new position (use a hard cut instead of a fast pan). D C: `Cut()` blends with `VTBlend_EaseInOut` exponent 2 (`ACDirector.cpp:943`); a blend between two rooms is a fast pan, so prefer hard cuts or blend only within one space.
47. Constant rotation speed until the limit (ease out near limits). D: pitch limits (`ViewPitchMin/Max`).
48. Developing only for one headset. -
49. Testing with a narrow group (include children and beginners; ask about nausea). S: one human tests; ask him about nausea after the roll and shake.
50. One universal camera algorithm (define prioritised rules, iterate). D C: the whole architecture advice.

### Inferences
- The items that most threaten this game's fights are 5, 6, 8 and 12 (collision and competing forces), 31 and 35 (assist), 42 and 43 (FOV punch and shake as accessibility) and 46 (blends between rooms). The project already honours 7, 13, 33, 34 and 35.
- Cheapest new actions from the complete list: expose a "reduce shake and punch" setting (43, 44, 42: `ac.Kick`, `ac.Handheld`, `ac.Punch`, `ac.RunWiden`) in `ACSettings.cpp`; limit lag with `CameraLagMaxDistance`; add the backward ray (12) and whiskers (5) to the boom; make story-to-play cuts hard and check the control yaw (18, 20, 46).

### Gaps
- The list is from a translation with paraphrased titles; the talk's own wording was not read. Item numbers and wording agree across the two secondary sources for items 1 to 16.

---

## Pass 2 addendum B: the trauma-based shake talk, what is now known

### Takeaway
The talk's slides could not be opened (the fetch failed on a TLS error), but a talk summary with timestamps and three implementations give the model and its numbers. Trauma and shake are two variables; shake is trauma squared or cubed; noise is Perlin with a different seed per axis; apply as an offset; rotation beats translation in 3D.

### Cited Findings
- Trauma is kept apart from the shake, added on events and decreasing over time; shake follows trauma squared or cubed (non-linear feels more realistic); in 3D rotational shake feels better than translational, which can push the camera into a wall; never move the base camera, add the shake offsets on top; Perlin noise is smoother, frame-rate independent, works in slow motion, has an adjustable frequency (for example to imitate hand-held), is reproducible, and needs different seeds per channel; avoid shake in VR. — [talk summary with timestamps (AI-generated)](https://videohighlight.com/v/tu-Qe66AvtY), slides at [the author's site](http://www.mathforgameprogrammers.com/gdc2016/GDC2016_Eiserloh_Squirrel_JuicingYourCameras.pdf) (not openable)
- The same summary covers smoothing: asymptotic follow (`X += (target - X) * 0.1` per frame), follow horizontally always but vertically only on landing, tune up, down and sideways convergence separately, multiply by time scale for frame rate. — same summary, 16:02 to 20:14.
- Implementation numbers (third-party): trauma decay 1.5 per second, exponent 2, frequency 25, translation max 0.5, angle max 2 (demo 15, 15, 10) — [Roystan](https://roystan.net/articles/camera-shake/); a Godot kit with 3D defaults of 3, 3, 2 degrees (pitch, yaw, roll), frequency 14 Hz, decay 0.9 per second, exponent 2 (the page says 2 or 3 feel best), 3D offsets zero, an example impact adding 0.4 trauma, a "Reduce Motion" setting that turns all procedural camera motion off — [StraySpark docs](https://www.strayspark.studio/docs/godot-camera-system/noise-and-shake); a Roblox module that sets yaw to 60 percent of pitch and roll to 25 percent (reported by a search summary, not opened).

### Inferences
- A defensible parameter set for this project (estimates, drawn from those numbers): max angles pitch 3, yaw 1.8, roll 0.75 degrees (the Roblox ratios applied to the Godot pitch), frequency 14 to 18 Hz, exponent 2, offsets zero, trauma added 0.25 light, 0.45 heavy, 0.6 parry or shot, decay 1.5 per second for a rumble and the existing 6 per second for the quick kick. Compare the project's current kick: about 3.7 degrees of pitch at its cap, sine-based, 6 per second decay (`ACPlayer.cpp:609-623`).
- Following the talk: keep the shake as an offset on the final camera rotation (the project does: `SetRelativeRotation` of the camera under the arm, `ACPlayer.cpp:620`), so shake never moves the arm into a wall.

### Gaps
- The slides, the talk's own numbers and the "3, 22, 73 percent" figures remain unverified.


---

## Pass 2 addendum C: white balance sign (resolves the open question in "Colour science" above)

### Takeaway
By the 5.9 header, the reel grade's white-balance numbers are probably backwards: the court's 7300 will read warmer, not cooler, and the fire's 5800 will read cooler, not warmer, unless the volume is set to the "Color Temperature" mode. One frame on screen settles it.

### Cited Findings
- `WhiteTemp` is documented as "the color temperature or white balance in degrees Kelvin which the scene considers as white light" (UI range 1500 to 15000); `TemperatureType` is `TEMP_WhiteBalance` (first enum value, the default) or `TEMP_ColorTemperature`, which "is the inverse of the White Balance operation". — [Scene.h lines 65 to 70 and 1505 to 1511](file:///C:/Program%20Files/Epic%20Games/UE_5.9/Engine/Source/Runtime/Engine/Classes/Engine/Scene.h)
- Epic's colour page: with White Balance, higher Temp gives a warm, yellow look and lower a cool, blue look. — [Epic, colour grading](https://dev.epicgames.com/documentation/en-us/unreal-engine/color-grading-and-the-filmic-tonemapper-in-unreal-engine)
- Project: the court reel sets `WhiteTemp` 7300 with the comment "Cooler" (`ACDirector.cpp:2116-2117`); the fire sets 5800 "warmer" (`:2131-2132`); the settings slider sets `6500 - 1500 * Unit`, commented "a lower white point makes a warmer picture" (`ACSettings.cpp:805-806`). No `TemperatureType` override was found in `Source/` (grep for `TemperatureType` was not run on `Scripts/`; `make_sets.py` global look sets none in the lines read).

### Inferences
- In White Balance mode the number names the light that the picture treats as white: 7300 K "white" means the picture is warmed to cancel a blue light, so 7300 looks warm and 5800 looks cool. All three project comments assume the opposite. The fix, if a frame confirms it, is to swap the numbers (court 5700 to 5800, fire 7000 to 7300), or set `bOverride_TemperatureType = true` with `TemperatureType = TEMP_ColorTemperature` and keep the numbers. Cost 10 minutes; lifts Theme and Visuals (the record versus the cut is the film's core contrast), risk low; it changes every reel, so judge from the player's camera.
- The grade's other channels (saturation 0.80, contrast 0.93 for the record) do not depend on this; the court may still read flat and pale while reading slightly warm.

### Gaps
- Not verified on screen: no editor was run. A later grep of `Scripts/` and `Source/` found no `TemperatureType` or `temperature_type` override anywhere, so the default (White Balance) applies.
