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

