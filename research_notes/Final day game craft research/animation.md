# Game animation craft and Unreal animation systems: making limited, imperfect motion data look good in play

Scope note: this is a research pass of about 35 tool calls. Epic's docs site served full text for only some pages (the Motion Warping page was labelled 5.9; the others were not version-labelled in the fetch). Several Epic pages (Pose Search, Stride Warping, the UE 5.8 sample-project blog) returned empty or HTTP 403 and are listed under Gaps. Items marked "(author knowledge, unverified here)" in Inferences come from general Unreal engineering knowledge, not from a source fetched in this pass. Check them in the editor before relying on them. Project check by read-only grep: `ACAnim.cpp` already calls `AnimationCore::SolveTwoBoneIK`; a `Hitstop(seconds)` function exists in `ACCombatSubsystem` and is called from about 20 places with 0.03 to 0.5 s values (ac.Hitstop default 0.07, final blow 0.20). No inertialization, dead-blending, Motion Warping, AnimDynamics or Pose Search code exists in `AsCharged/Source`.

---

## 1. Principles: what makes an attack and a pose read; response versus weight

### Takeaway
Game animators apply the twelve principles under a hard budget: anticipation is the first thing designers cut and the thing that most makes a hit readable, so the craft is spending very few frames (even one) on it, holding strong key poses, and letting follow-through and recovery carry weight while the player regains control early. Telegraph length scales with the move's power and is a design lever for enemies.

### Cited Findings
- Anticipation prepares the viewer (crouch before a jump, arm pulled back before a punch). Designers want as little as possible and animators want more frames. Enemy telegraphs should run longer so players can read and dodge them. Longer wind-ups suit bigger, higher-damage moves, which creates a risk-versus-reward balance. — [Game Developer: The 12 principles of animation in video games](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Follow-through and overlap: in a punch the head and torso lead, the bent arm trails, and the arm snaps forward just before impact. Hold a strong pose after the action (an axe lifted back over the shoulder) to sell weight. Tip from the article: set a frame where the player regains control, so the follow-through can finish playing if no new input arrives. Hair and cloth can be driven by real-time physics. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Arcs: limbs should follow natural curves, because breaks from them are noticed. Mocap clean-up removes unnatural breaks; deliberate breaks can add realism, such as a head that snaps after a punch once the body stops. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Timing: a punch posed over 2 frames feels faster than one over 5; faster moves feel lighter, so a character should not jump straight to a full-speed run (add a lean and push-off). Holding a pose after a sword swing lets the player read it. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Exaggeration should be consistent across the project and is usually owned by the animation lead. Appeal is believability, not likeability; simple design, posing and clear silhouettes help characters stand apart. Many engines do not scale bones for squash and stretch because of memory cost, so animators suggest it by extending limbs in take-off and landing poses. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- From a Skullgirls animator: choose the important moments and emphasise them when frames are limited; even one frame of anticipation improves readability a lot; a smear can sell motion and fill the gap between poses and show start pose, path and end pose; follow-through (hair, cloth) can fill gaps when there is no time for in-betweens and balance the anticipation; overshooting by one frame and pulling back adds power; deliberately breaking or distorting limbs adds power because viewers rarely notice. — [80.lv: Tips on making fluid and powerful animations](https://80.lv/articles/tips-on-making-fluid-and-powerful-animations)
- GDC Animation Bootcamp talk "Fluid and Powerful Animation within Frame Restrictions" (Mariel Cartwright, Lab Zero) covers key frames, anticipation and timing when a designer says "six frames to deliver a punch". The search did not return its slides, only the description. — [GDC Vault](https://gdcvault.com/play/1020575/Animation-Bootcamp-Fluid-and-Powerful)
- Responsiveness trade: a game-feel analysis noted that dropping a character's rubbery anticipation in a jump gave "subpar animation" but better responsiveness. Advice to check input every frame so commands are not missed. — [Wayline: principles of good game animation](https://www.wayline.io/blog/principles-good-game-animation-player-experience-performance) (search summary; page not opened)
- Common mistakes (a technical animation article): a long crossfade into a clip that starts with a wind-up hides the anticipation, so it reads as unrealistic; fix by varying blend type or length per transition, or authoring the clip so its key poses appear only after the incoming clip has reached high blend weight. Also: blending out of a clip that has run out of motion causes a speed dip mid-blend (start the blend while the outgoing clip still has motion to cover the whole blend). — [Game Developer: Common mistakes in game animation](https://www.gamedeveloper.com/programming/common-mistakes-in-game-animation)
- Averaging the last few frames of analog input before acting (a few frames of latency) avoided wrong triggers from a stick sweeping through intermediate values, and the author found players did not notice once tuned. — [Game Developer: Common mistakes in game animation](https://www.gamedeveloper.com/programming/common-mistakes-in-game-animation)

### Inferences
- "Smooth blending can look worse than a snap": a long crossfade averages two poses, so the held key pose never appears and the wind-up is smeared (the source above says this for anticipation). For attacks, cut or inertialise in 2 to 4 frames and keep the key pose crisp; reserve long blends for locomotion and idle.
- For this project: the player's blows and the enemies' blows need different treatment. Player: minimum anticipation (1 to 3 frames of pose, then fast active frames, then a held end pose and early cancel). Enemy: longer, clearer tell (the project already has a "tell flare" per its commit log), because the tell is gameplay.
- What makes an attack read in 0.3 s (author synthesis from the sources above, not a single cited rule): one-frame-minimum anticipation, a strong silhouette at the extreme (weapon line away from the body), a fast active phase (2 to 3 frames), an overshoot of one frame then settle, then a hold that lasts longer than feels necessary. Pair with hit-stop and sound (see section 7).
- Response versus weight rule of thumb: put weight in the end (hold and recovery that can be cancelled by input) rather than the start (wind-up that cannot).

### Gaps
- No primary-source numbers for "startup frames that read" in third-person 3D melee at 30 or 60 fps; the cited sources give only the 1-frame minimum.
- The slides of the Lab Zero Bootcamp talk were not fetched.

---

## 2. Fixing bad clips cheaply (clean-up of video-derived data)

### Takeaway
The highest-return clean-ups for video-derived motion are: lock foot contacts, filter jitter conservatively (never flatten fast motion), fix rotation flips, make loops by matching first and last pose, and trim to strong poses. Unreal can do much of it in-editor with Animation Modifiers and the Animation Data Controller (Python), and Blender covers the rest.

### Cited Findings
- Blender: Graph Editor Smooth Keys (Shift+O) or a Smooth F-curve modifier handles high-frequency noise; the Butterworth filter named in a guide is a MotionBuilder tool, not Blender; suggested cutoff 6 to 12 Hz for body motion, filter conservatively because over-filtering feels floaty and robotic. — [MocapOnline: mocap clean-up workflow](https://mocaponline.com/blogs/mocap-news/mocap-data-cleanup-workflow) (as summarised by search; the Blender-specific claims are third-party)
- Euler filter only fixes spikes from rotation flips (360 degree jumps), not other glitches. — [Blender Artists thread](https://blenderartists.org/t/conventional-way-to-clean-up-recorded-animation/1243205)
- Foot sliding: caused when foot bones keep moving during contact; manual approach is to find contact frames (low velocity on the foot bone) and hold the foot position; add-ons such as Foot Flow and Mocap Bone Lock automate detection, smoothing, floor contact and locking. — [Foot Flow](https://foot-flow.pages.dev/)
- A simplification add-on suggests smoothing first (3 passes) then simplifying noisy mocap; its Decimate mode keeps every Nth key, and it also has RDP and Key Pose modes. — [Trimotion docs](https://superhivemarket.com/products/trimotion-animation-optimizer/docs)
- Blender's Cycles F-curve modifier loops mathematically but does not fix the pose mismatch at the seam; first and last keyframes must match. — [MocapOnline Blender guide](https://mocaponline.com/blogs/mocap-news/blender-motion-capture)
- Blender's built-in mocap "Clean noise" was reported not to be a median filter although its comments said so; verify its output. — [Blender add-ons issue 42476](https://projects.blender.org/blender/blender-addons/issues/42476)
- Daniel Holden's spring article: small half-life decay or critically damped springs remove sudden spikes ("jitter filtering"); larger half-life means smoother output but slower response; the exact damper is `x' = lerp(x, g, 1 - 2^(-dt/halflife))`, which is frame-rate independent unlike `lerp(x, g, k*dt)`. — [theorangeduck: Spring-It-On](https://www.theorangeduck.com/page/spring-roll-call)
- Root motion fix: do not add extra displacement at a constant rate across a clip (stationary segments then slide). Scale the existing motion curve proportionally so stationary parts stay at zero. For jump height, scale vertical velocity instead of adding evenly. — [Game Developer: Common mistakes](https://www.gamedeveloper.com/programming/common-mistakes-in-game-animation)
- Write verification and fix-up scripts that run across all clips (flag for manual review, fix known issues, add metadata at frames) instead of fixing issues one at a time. — [Game Developer: Common mistakes](https://www.gamedeveloper.com/programming/common-mistakes-in-game-animation)
- Unreal Animation Modifiers: native or Blueprint classes applied to an Animation Sequence or a Skeleton (a skeleton-level modifier affects every sequence on it). OnApply may change, add or remove animation data and OnRevert restores it. Created as a Blueprint with parent Animation Modifier, applied from Window > Animation Data Modifiers; the page's own example generates foot sync markers from frames where a foot reaches the ground. The library offers curve and notify track add/remove, float curve keys, notify events, sync markers, Get Bone Pose(s) (local space, convert yourself). — [Epic: Animation Modifiers](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-modifiers-in-unreal-engine) (page not version-labelled in fetch)
- Animation Data Controller (editor scripting): the Python class exposes curve removal methods with a `should_transact` flag; the C++ interface `IAnimationDataController` lists `SetCurveKeys`, `RemoveCurveKey`, `SetBoneTrackKeys` (Blueprint API), bracket calls to group edits into one undo. Signatures were not confirmed for the current version. — [Epic Python API: AnimDataController](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimDataController) and [IAnimationDataController](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/IAnimationDataController)

### Inferences
- Priority order for AI-video clips (author synthesis): (1) trim to the strong poses, cutting the first and last 5 to 10 frames where video-to-motion usually drifts; (2) Euler/quaternion continuity pass; (3) light low-pass at the 8 to 12 Hz region on all channels except the weapon hand during the active frames; (4) foot-contact lock on idle, walk and limp clips; (5) loop closure by cross-fading the last N frames into the first N (or inertial-style offset decay across the clip, which is exactly the offset spring in Holden's article); (6) retime with a curve so the active frames are faster than the rest.
- The loop jump the human reported is a pose mismatch at the seam; the cheap fix in C++ is to run an offset-decay at the loop point (store `last_pose - first_pose`, decay it with a half-life near 0.1 s), applied to bone rotations. This is the same maths as inertialization and needs no Animation Blueprint if the project already poses bones itself (author knowledge, unverified here).
- Do cleaning as a batch script (Blender Python or Unreal Python through Animation Data Controller) over every clip, as the article recommends, so a new clip gets the same treatment.

### Gaps
- No primary source for exact Unreal animation compression (curve compression) settings; not researched.
- No cited Unreal-native tool for foot-lock on arbitrary skeletons other than the Animation Modifier route; IK Rig foot-placement details not verified.

---

## 3. Blending: inertialization, dead blending, layered blends, from C++

### Takeaway
Inertialization stores the pose offset at a transition and decays it, so only one animation is evaluated and short blends look good; Dead Blending extrapolates the outgoing pose and cross-fades, handling large pose gaps and respecting blend curves at the cost of some stiffness and damping. Both are Animation Graph nodes, so using them without a hand-authored Animation Blueprint means either a tiny ABP with one node or reimplementing the offset-decay in C++.

### Cited Findings
- Epic's Inertialization node records the offset between incoming and outgoing animations and fades it out. It ignores transition blend curves. Once an inertial blend is active the source pose is no longer evaluated, so Anim Notifies from the source stop firing. The node must come after the request source (not necessarily directly after). A single node can handle several requests (minimum requested duration used); a request with no matching node produces a Message Log runtime error. Keep blends short; frequent interruptions degrade quality. Settings: default blend profile, filtered curves. — [Epic: Animation Blueprint Blend Nodes](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine) (fetched via the generic URL; version not stated)
- Dead Blending node: predicts the outgoing pose's future and blends with the incoming; generally better with large pose differences but can look stiffer; respects transition blend curves; the page labels it Experimental and does not recommend shipping reliance on it. Settings: Default Blend Duration/Profile/Mode/Curve, Blend Time Multiplier, Filtered Curves/Bones, Extrapolation Half Life (Default/Min/Max), Maximum Velocities (defaults 500 cm/s, 360 deg/s, scale 4.0, curves 100), Linearly Interpolate Scales, Preallocate Memory (faster, more memory), Show Extrapolations (debug). — [Epic blend nodes](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine)
- Forum claim that dead blending left experimental status in May 2024 could not be confirmed from an official source and the documentation still labelled it experimental. — [Epic forum: Stability of the Dead Blending Node](https://forums.unrealengine.com/t/stability-of-the-dead-blending-node-in-animation-workflows/2670429)
- Dead Blending was added in UE 5.3 as a drop-in replacement for Inertialization (blog dated 13 Aug 2023); it stores the pose at transition and uses per-joint, per-axis half-lives from a heuristic (defaults: scale 0.3, min 0.1, max 1.0 s); it can damp motion more than standard inertialization; joint limits are respected "almost always". — [theorangeduck: Dead Blending Node in Unreal Engine](https://www.theorangeduck.com/page/dead-blending-node-unreal-engine)
- Dead blending versus offset inertialization: the offset method needs both animations evaluated with velocities at the transition frame; dead blending needs only the current pose and a finite-difference velocity, extrapolates the source, then cross-fades. Crossfading can damp destination detail and give foot sliding or a mushy feel; with heuristic extrapolation keep blends short (about 0.2 s is "normal" but already shows jitter with plain linear extrapolation). — [theorangeduck: Dead Blending](https://www.theorangeduck.com/page/dead-blending)
- Inertialization maths (Holden): store `(src + offset) - dst` for position and velocity at the transition; each frame decay the offset with a decay spring and output `in + offset`. Decay spring (goal 0, `y = 2 ln2 / halflife`): `j1 = v + x*y`, `x' = e*(x + j1*dt)`, `v' = e*(v - j1*y*dt)` with `e = exp(-y*dt)`. Overshoot is possible but decay is smooth and fast. — [theorangeduck: Spring-It-On](https://www.theorangeduck.com/page/spring-roll-call)
- Layered Blend Per Bone: Branch Filter (bone name plus Blend Depth: positive tapers weight through children, 0 means full weight on the bone and all children, negative favours the base pose) or Blend Mask; Mesh Space Rotation Blend toggles mesh-space versus local-space rotation blending (the usual way to keep an upper-body layer from inheriting hip sway); Curve Blend options Override, Do Not Override, Normalize By Weight, Blend By Weight, Use Base Pose; Blend Root Motion Based on Root Bone. — [Epic blend nodes](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine)
- Blend Poses by Bool, Int, Enum perform time-based blends with a Blend Time per pose and a selectable transition type. — [Epic blend nodes](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine)
- C++ playing: `UAnimInstance::PlaySlotAnimationAsDynamicMontage(Asset, SlotName, BlendIn, BlendOut, PlayRate, LoopCount)` is callable from C++; only one asset can play at a time per slot group; forum posters report an Animation Blueprint with a Slot node is needed for it to be visible, and that a mesh in single-node mode with a manually assigned AnimInstance did not play it (anecdotal). Epic's guidance: do not touch the UAnimInstance from anim graph node Update/Evaluate (can run on worker threads). — [Epic API: PlaySlotAnimationAsDynamicMontage](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UAnimInstance/PlaySlotAnimatio-) and [forum: strictly from C++](https://forums.unrealengine.com/t/how-can-i-play-animations-strictly-from-c/330140)
- Known issue: with a Montage using the Inertialization blend mode, one forum report says no blend happens under either Inertialization or Dead Blending. — [Epic forum](https://forums.unrealengine.com/t/the-inertialization-blend-mode-for-montages-does-not-work-anymore/1973743)

### Inferences
- Cheapest authoring route (author knowledge, unverified here): create one Animation Blueprint asset in Python or in the editor with a parent class set to the project's C++ `UACAnimInstance`, containing only `Slot (DefaultSlot) -> Inertialization -> Output Pose`. No hand wiring beyond that; the C++ plays dynamic montages with `Montage_Play` and blend settings of "Inertialization" mode. That gives the node without an authored graph of logic. Cost: about 30 to 60 minutes including the montage-inertialization bug check above.
- Alternative with no graph at all: since the project already poses bones in C++ (`SolveTwoBoneIK`), implement a per-bone rotation offset decay (section 2) on transitions. Cost: about 2 to 4 hours (double that per project rules). It is frame-rate independent with the exact spring formula above.
- Blend profiles (per-bone blend times) are referenced by Epic's docs only as selectable settings here; the behaviour details were not fetched. Use is: slower blend on spine/head bones and faster on hands, so heads do not snap while hands do.
- For a "limp" or kneeling clip with a different base pose, Dead Blending with a short duration is likely safer than Inertialization when the pose gap is large; for attack-to-attack chains inertialization with 0.1 to 0.15 s is the standard recommendation (author estimate, not cited).

### Gaps
- Epic's blend nodes page did not describe Blend Profiles internals, Slot, sync groups or sync markers; not covered in this pass.
- Whether the Dead Blending node is still labelled Experimental in 5.9 was not confirmed.

---

## 4. Procedural layers that add life

### Takeaway
Layer cheap, additive, noise- and spring-driven motion on top of clips: breathing, blinks, eye darts, head-lag look-at, springs on hair and coat tails. For limited clips this gives continuous life during holds. Pick the lightest spring system that works: AnimDynamics for a few single bodies, Rigid Body for collision-aware chains, Spring Controller only for simple bounce, and note that a head-skinned long mane needs bones to move.

### Cited Findings
- AnimDynamics: low-cost solver (simplified boxes, no collision) for necklaces, bracelets, packs, wires, hair, cloth; Linear, Angular and Planar constraints; chain mode needs Bound Bone and Chain End and is much more expensive; overlapping chain constraint boxes cause flailing; default box extents may block all motion so reduce them; damping defaults 0.7 and values below 0.7 have no effect; Num Solver Iterations Pre Update about four times Post Update; wind scale; do not use World simulation mode with teleporting characters; Angular Bias towards 1.0 if single-body forces look delayed; Do Update/Do Eval toggles help compare with the base animation. — [Epic: AnimDynamics](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-animdynamics-in-unreal-engine)
- Rigid Body node is positioned by Epic for ponytails, chains and other hanging bones that need collision; forum users call it the successor to AnimDynamics, lighter, but it can still try to separate joints when translation is locked. — [Epic: Rigid Body node](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-rigid-body-in-unreal-engine) and [forum: AnimDynamics vs Rigidbody](https://forums.unrealengine.com/t/anim-dynamics-vs-rigidbody/105354)
- Spring Controller: quick to set up; forum reports translation X, Y and Z were in world space (not local) and complaints of jitter. — [forum: Spring controller](https://forums.unrealengine.com/t/337779)
- Spring maths for your own secondary motion (frame-rate independent): exact critically damped spring with half-life parametrisation; spring character; quaternion spring using scaled angle-axis; `damping = 4 ln2 / halflife`, `stiffness = (2 pi f)^2`, damping ratio 1 is critical, below 1 under-damped (bouncy). — [theorangeduck: Spring-It-On](https://www.theorangeduck.com/page/spring-roll-call)
- Blink timing: adult blink about 10 per minute, each 300 to 400 ms, closing about twice as fast as opening; game-dev guide: random wait 2 to 6 s, about 1 in 8 a quick double blink after 200 to 400 ms, 2 to 4 s intervals while engaged and 4 to 7 s idle. — [Georgia Tech / Univ. study PDF (final report)](https://dreuarchive.cra.org/2014/Moore/uploads/3/0/4/2/30422230/final_report.pdf) and [Abratabia facial animation guide](https://www.abratabia.com/ai-talking-characters/facial-animation.php) (second is a lower-quality secondary source)
- Saccades: the "Eyes Alive" model (Lee, Badler, Badler, SIGGRAPH) is the standard reference; adding microsaccadic jitter as pink (1/f) noise was rated more natural than unfiltered jitter or none; a practical recipe re-rolls a gaze offset every 200 to 600 ms within about +/-2 degrees, running gaze before blink in the update order. — [Eyes Alive PDF](https://www.cis.upenn.edu/~badler/papers/EyesAlive.pdf) and [Abratabia guide](https://www.abratabia.com/ai-talking-characters/facial-animation.php)
- Unreal's strand hair simulation runs in Niagara on the GPU and is separate from the anim graph. — [Epic: Hair physics overview](https://dev.epicgames.com/documentation/unreal-engine/hair-physics-in-unreal-engine---overview) (search summary; not opened)

### Inferences
- Breathing and idle noise: author knowledge, unverified here: add a small sine on chest/spine rotation (about 0.2 to 0.3 Hz, 0.5 to 1.5 degrees pitch) plus a slow noise (Perlin, under 0.1 Hz) on head and shoulders with different phases per character, so holds never freeze. This is the cheapest high-return item for the scenes with still figures (judge, dock, kneeling).
- Head and eye look-at: not found as a cited source; the standard craft (author knowledge) is eyes lead by a few frames, head follows with a spring of about 0.15 to 0.25 s half-life, clamp to about 60 to 70 degrees of head yaw and 30 to 45 degrees of eye angle, the body follows only beyond that. Use the quaternion spring from Holden for the head rotation.
- Kneeling woman's stiff hair swing (skinned to the head): a spring-damped bone chain is impossible if the hair is skinned only to the head bone. Options by cost: (a) add 3 to 5 hair bones with weights painted by script (hours), then AnimDynamics or Rigid Body chain; (b) cheaper cheat: run the head bone's own motion through a lagged spring and apply a small delayed rotation to the head bone only for the mane region, not feasible without a separate bone; (c) reduce the head's own swing amplitude and filter it with a larger half-life (minutes) so the hair no longer swings stiffly. Option (c) is the quickest and is the safe choice on the last day.
- Coat tails, holsters: AnimDynamics on single bodies (one box each, damping at or above 0.7) is the lighter option per Epic's own description; chain only if the tail has 3 or more bones.

### Gaps
- Kawaii-style bone physics, Chaos cloth and the Physical Animation component were not researched in this pass, nor were look-at head-lead timings and aim offset specifics.
- Spring Controller facts are only from old (UE4-era) forum posts; verify in the editor.

---

## 5. Unreal systems worth knowing

### Takeaway
For a C++-only jam project the realistic wins are Motion Warping (align an attack or an interaction to a target), the Inertialization node, two-bone IK (already in), and AnimDynamics/Rigid Body. Pose Search, motion matching, Chooser tables, Mover and Full Body IK are real systems but are heavy to adopt on the final day with auto-rigged AI meshes and a handful of clips.

### Cited Findings
- Motion Warping (documented for UE 5.9): enable the Motion Warping plugin; animation asset needs EnableRootMotion; in a Montage add the Motion Warping notify state on the Notifies track; set Root Motion Modifier (Scale, or Skew Warp that matches location and rotation at the window's end) and a Warp Target Name; add a Motion Warping component to the character; call Add or Update Warp Target (also from Transform, from Location) using the same name; Warp Point Anim Provider None/Static/Bone; Warp Translation, Ignore Z Axis, Warp Rotation, Rotation Type Default or Facing, Warp Rotation Time Multiplier (0.5 on a 2 s window reaches final rotation in 1 s); runtime nodes Add Root Motion Modifier Skew Warp, Add Scale, Disable All. The page does not cover C++. — [Epic: Motion Warping (UE 5.9)](https://dev.epicgames.com/documentation/en-us/unreal-engine/motion-warping-in-unreal-engine)
- C++: `UMotionWarpingComponent::AddOrUpdateWarpTargetFromLocation(FName, FVector)` exists in the MotionWarping plugin (add the module to public dependencies). A forum poster reported editor-added warp notifies did not work for them in C++; another thread reports warping not triggering in a repeating montage. Treat as anecdotal. — [Epic API: UMotionWarpingComponent](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/MotionWarping/UMotionWarpingComponent), [forum: Motion Warping in C++](https://forums.unrealengine.com/t/motion-warping-in-c/1415056), [forum: repeating montage](https://forums.unrealengine.com/t/issue-with-motion-warping-not-triggering-correctly-in-repeating-montage/2688543)
- Game Animation Sample Project (GASP): Epic's free sandbox with 500+ animations for pre-production and motion-matching best practice; animation selection is mostly Choosers and Proxy Tables, with Pose Warping to cover gaps; the 5.7 update added an experimental Pose Search column in Choosers, a slide mechanic and a new foot-placement Control Rig; a 5.8 update (August 2026, search summary only) is reported to add Choosers holding Pose Search databases, a Pose Match column, Pose Search Interaction Assets for multi-character animation and a ragdoll pawn. — [Epic: GASP blog](https://www.unrealengine.com/blog/game-animation-sample), [5.7 update](https://www.unrealengine.com/tech-blog/explore-the-updates-to-the-game-animation-sample-project-in-ue-5-7), [5.8 update](https://www.unrealengine.com/tech-blog/download-the-latest-game-animation-sample-project-now-updated-for-ue-5-8) (5.7 and 5.8 pages returned HTTP 403 to the fetch tool; the facts come from search summaries)
- UE 5.7 release notes list the Pose Search field in Choosers as Experimental. — [Epic: UE 5.7 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-7-release-notes)
- Motion matching background: Ubisoft's For Honor work (Simon Clavet GDC 2016 "Motion Matching and The Road to Next-Gen Animation"); Learned Motion Matching (Holden et al.) trades memory for networks and was used in Far Cry 6's tooling. — [GDC Vault 1022985](https://gdcvault.com/play/1022985/contactUs), [Ubisoft La Forge: Learned Motion Matching](https://www.ubisoft.com/en-us/studio/laforge/news/3NWqwcMU9lMfumgfPAEfka/learned-motion-matching)
- IK: two-bone IK node with the weapon's second-hand socket as target and shoulder/elbow/hand chain is the simple approach; Control Rig gives more flexibility and constraints; IK Rig node goes late in the AnimGraph (after locomotion) with exposed goal position/rotation and alpha; known pitfall: a hand goal drifting off a grip when aiming up or down; IK is poor for extreme grips (spear, claymore) where per-grip poses are better. — [forum: handling left hand](https://forums.unrealengine.com/t/handling-left-hand-for-dynamic-two-handed-melee-animations/2695878), [forum: two-handed weapon](https://forums.unrealengine.com/t/how-do-i-get-a-character-to-hold-a-two-handed-weapon/2590111), [Epic: IK Rig in Animation Blueprints](https://dev.epicgames.com/documentation/unreal-engine/ik-rig-in-animation-blueprints-in-unreal-engine)
- MetaHuman Animator: output applies to MetaHuman characters or characters adopting the MetaHuman facial description standard; for custom meshes the path is Mesh to MetaHuman; Live Link Face needs an iPhone 12 or later; a stylised blendshape character can use Live Link but not Animator's blendshape-less workflow unless rebuilt through Mesh to MetaHuman. — [MetaHuman: Animator introduction](https://www.metahuman.com/news/delivering-high-quality-facial-animation-in-minutes-metahuman-animator-is-now-available), [forum: MetaHuman rig to stylised characters](https://forums.unrealengine.com/t/metahuman-rig-to-stylized-cartoony-characters/1200631/3)

### Inferences
- Motion Warping suits: the lunge toward a target, a parry-stagger alignment, a grapple or kill that must end at a known spot, the match-strike or gavel interaction landing on a prop. It needs root motion on the clip; clips converted from video may have no root motion, so a pre-step (extract root from hips as in section 2) is needed. Cost to try: 2 to 3 hours with the plugin from C++; a cheaper alternative is to warp in code (lerp the actor toward the target along the active window with an ease-out), which the project's own code can do in under an hour (author estimate).
- Pose Search, Mover, Chooser, FBIK, ML Deformer: poor fit for the last day. Pose Search needs many clips per database; the project has few. ML Deformer and MetaHuman Animator target MetaHuman or high-end deformation workflows and do not help auto-rigged AI meshes. None of these were verified in 5.9 in this pass.
- A cheap "cheat" that keeps faces alive without lip sync: blinks and saccades (section 4) plus a jaw-open driven by voice amplitude if the mesh has a jaw bone (author suggestion).

### Gaps
- Pose Search documentation, Stride Warping/Orientation Warping/Foot IK pages, Mover and Chooser reference pages returned empty content or were not fetched; their 5.9 status and settings are not verified here.
- Control Rig and Full Body IK node settings (iterations, pole vectors, bone settings) were not retrieved from an Epic source.
- Live Link, Animation Layers and root motion sources were not researched.

---

## 6. Hands and props

### Takeaway
Two-bone IK for the off hand to a socket is the standard cheap method, with per-grip finger poses layered on top; where IK fails (extreme grips, large pitch), authored poses per grip beat it. The project already solves holds per body and layers one-frame grip clips over the fingers (per its own FACTS file).

### Cited Findings
- See the IK items in section 5: two-bone IK to a second-hand socket, IK Rig late in the graph, drift-off-grip pitfall when aiming up or down, per-grip poses for extreme grips. — [forum: two-handed weapon](https://forums.unrealengine.com/t/how-do-i-get-a-character-to-hold-a-two-handed-weapon/2590111), [forum: gun grip bending](https://forums.unrealengine.com/t/what-can-i-do-to-make-the-hand-hold-the-grip-of-the-gun-even-while-the-character-is-bending-downward-or-upward/1779249)
- Layered Blend Per Bone with a bone filter (section 3) is the standard way to put fingers or an arm on top of a base clip. — [Epic blend nodes](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-blend-nodes-in-unreal-engine)

### Inferences
- Wrist breaks come from solving the hand position but not limiting the forearm twist; clamp wrist rotation to about +/-60 degrees flexion and split twist between forearm and wrist (author knowledge, unverified here).
- Re-socketing at draw: attach the prop at a hand-to-holster transition by a timed notify in the middle of the draw clip; during the transition lerp the prop's transform across 3 to 5 frames rather than snapping (author suggestion).

### Gaps
- No cited source on finger-pose authoring standards or re-socketing practice; Epic's attach and socket docs were not fetched.

---

## 7. Combat animation: phases, cancels, hit detection, hit-stop, paired moves

### Takeaway
A melee move is startup, active, recovery, with cancel windows; hit-stop (a short freeze at contact, outside those phases) is the cheapest weight-and-impact tool, usually paired with sparks, shake and sound. Hit detection should be animation-driven (sweeping between frames) and weight can come from hold and hit-stop instead of long recoveries.

### Cited Findings
- Hitlag (hitstop, hitfreeze, hitpause) freezes characters at the point of collision; without it a hit feels weaker and is harder to register; designers pair it with hit sparks, screen shake, particles and sound; hit-stop sits outside the startup/active/recovery measurement. — [Critpoints: hitstop explained](https://critpoints.net/2017/05/17/hitstophitfreezehitlaghitpausehitshit/), [Designing Game Feel: a survey (arXiv 2011.09201)](https://arxiv.org/pdf/2011.09201)
- Typical fighting-game values from one estimate: about 9 frames of freeze for light attacks, 11 for medium, 13 for hard (varies by game); cancels during hit-stop take effect at the end of the freeze, and Street Fighter 2's 2-in-1 cancel window was partly a side effect of hit-stop extending the window. — [Capcom SF seminar column](https://game.capcom.com/cfn/sfv/column/131545?lang=en), [Sonic Hurricane: impact freeze](https://sonichurricane.com/?p=1043)
- Varying startup, active and recovery frames creates counterplay options; anticipation and recovery times make actions feel physical. — [Designing Game Feel survey](https://arxiv.org/pdf/2011.09201)
- Follow-through with early control return ("set a frame where the player regains control") is the standard way to keep weight without long locked recoveries. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Impact via skipped in-betweens and smear frames is used in stylised film animation (Spider-Verse: mostly 12 unique images per second on a 24 fps timeline, alternating ones and twos by character and scene; smear geometry instead of motion blur, in-betweens skipped on hard impacts). — [VFX Voice](https://vfxvoice.com/?p=5908138), [Creative Bloq](https://creativebloq.com/features/how-into-the-spider-verse-got-its-mind-blowing-look), [lilys.ai transcript summary](https://lilys.ai/notes/1090587) (the last is a weak secondary source)
- One result (mygamedesign-frontend page) quoted invented-looking formulas and specific frame figures for named games without sources; those numbers should not be used.

### Inferences
- At 60 fps, the project's hit-stops (0.03 to 0.09 s on normal hits, 0.20 s on finals per the grep) correspond to about 2 to 5 frames and 12 frames; the fighting-game numbers above (9 to 13 frames at 60 fps, 0.15 to 0.22 s) are heavier than the project's normal hits, so a light hit at 0.07 s is on the low side of the estimate. Tuning belongs to the human's hand (the project rule: feel numbers are his); expose through the existing `ac.Hitstop` variable.
- Animation-driven hit detection (author knowledge, unverified here): each tick, sweep a capsule from the weapon's previous-frame socket transforms to the current ones (tip and base), and subdivide the sweep when speed exceeds one capsule radius per frame; register each victim once per swing. This avoids missed hits at low frame rates.
- Paired moves and synced kills: author both bodies' clips from the same video or the same timeline, anchor with Motion Warping or a code-driven alignment to a shared pivot at the start; if clips are from separate video-to-motion runs they will not match, and holds plus a cut away at the contact moment hide the mismatch. Epic's GASP 5.8 Pose Search Interaction Assets target multi-character animation (search summary only, unverified in 5.9).
- Root motion versus code motion in attacks: root motion keeps the foot plant honest but loses player control and demands clean clips; code motion with a curve-driven forward speed (speed scaled proportionally, per the article) gives control and works with imperfect clips. For video-derived clips with no root, code motion is the practical choice.
- Staggers: a 4 to 8 frame additive flinch plus hit-stop plus a short slide of 20 to 40 cm decayed over 0.2 s reads as weight without a long clip (author estimate).

### Gaps
- No primary-source data on animation-driven sweep implementations in Unreal specifically; `UAnimNotifyState` ticking with sockets is the usual route (not cited).
- Hit reactions with physical animation and partial ragdoll blends were not researched (Physical Animation component settings, `SetAllBodiesBelowSimulatePhysics`, blend weight curves).

---

## 8. Cinematic acting on a budget (still figures, holds, cuts)

### Takeaway
Held poses read as intent when something small stays alive (breathing, blinks, an eye lead) and the cut or camera move carries energy. Limited-animation traditions get power from key poses, smears, held frames and impact skipping rather than smooth in-betweens.

### Cited Findings
- Spider-Verse animated mostly on twos and alternated with ones to change the speed and impact of movement; hair and cloth had to adapt to the held frames; a purely stepped look can feel stiff if every second frame is posed ("doesn't have a nice flow"). — [VFX Voice](https://vfxvoice.com/?p=5908138), [Creative Bloq](https://creativebloq.com/features/how-into-the-spider-verse-got-its-mind-blowing-look)
- Holding a pose after a sword swing lets the player read it. — [Game Developer: 12 principles](https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games)
- Choose key moments to emphasise when frames are limited. — [80.lv: tips](https://80.lv/articles/tips-on-making-fluid-and-powerful-animations)

### Inferences
- Stylised options that hide imperfect clips (author synthesis): play the character on twos in the film beats only (step the pose update every second frame via a time quantiser), which hides video-to-motion jitter and matches "limited animation"; do not use it in play because response drops. Hair and cloth springs must then also step or they will contradict the held body (the Spider-Verse note above).
- Staging still figures: hold the pose, weight shift once per 3 to 6 s, head lead 4 to 6 frames before the body turns, eyes lead the head, a blink on every thought change (blink on a head turn is a known cue; author knowledge, unverified here).

### Gaps
- Studio Ghibli, Japanese limited-animation, and film-editing sources on holds and cuts were not found (a Ghibli query returned nothing).
- No source on "weight shift timing" numbers; the figures above are author estimates.

---

## 9. AI motion tools in late 2026: state, artefacts, clean-up that matters

### Takeaway
Video-based motion capture remains weakest at foot contact (sliding, floating), jitter on overlapping or fast motion and root drift; vendors offer foot-lock modes and filters, and research is moving to physics-based refinement. Professionals treat foot-contact correction as the key clean-up step.

### Cited Findings
- Common leftover artefacts: floating, mesh interpenetration, phantom contact, foot sliding (an arXiv paper categorising artefacts from professional feedback); 2026 papers say physics-based tracking mitigates floating and foot sliding and predicted dynamics as soft constraints reduce jitter. — [arXiv 2601.19036](https://arxiv.org/html/2601.19036v1), [arXiv 2605.26879](https://arxiv.org/pdf/2605.26879) (summaries only; papers not read in full)
- Rokoko Video: foot sliding because it relies on visual data; overlapping movement causes jitter needing manual smoothing. DeepMotion: foot-lock modes (Auto, Always, Never, Grounding) and a pose filter that reduces jitter but can lose accuracy. Move.ai users report slight joint drift on fast movement and occasional foot sliding, with foot contact correction as the key step. — [StraySpark: AI mocap comparison](https://www.strayspark.studio/blog/ai-mocap-indie-developers-2026-comparison), [WaveSpeed: DeepMotion review](https://wavespeed.ai/blog/3d-model-access/deepmotion-review/), [Rokoko Video review](https://aiindigo.com/blog/rokoko-video-review-2026-high-fidelity-motion-capture-without-the-suit) (vendor-adjacent and review-blog sources; treat as unverified)
- NVIDIA GEM recovers 77-joint full-body motion (body, hands, face) from monocular video using the SOMA body model; repository states Apache 2.0 for commercial use; SOMA technical report March 2026 (arXiv 2603.16858); the SOMA Retargeter's pipeline uses multi-objective IK with joint limits, feet stabilisation for ground contact and per-DOF clamping. — [NVlabs GEM-X](https://github.com/NVlabs/gem-x), [arXiv 2603.16858](https://arxiv.org/pdf/2603.16858), [SOMA retargeter](https://github.com/NVIDIA/soma-retargeter)
- Reallusion iClone Video Mocap lets users fix issues in-app (pay-per-use). — [Reallusion](https://www.reallusion.com/iclone/video-mocap)

### Inferences
- The project's chosen route (generated video then GEM-X) fits the above: clean-up order is root and foot contact first, jitter second, loop and trim third (section 2).
- GEM-X is a motion estimator, so expect: foot slide, root drift, hand and finger jitter, wrist noise, loss at occlusion, and a drift of the hips height; test clips on contact phases first.
- The licence matters for the jam: log GEM-X and any retargeter in "Sourced assets" or tool lists as the project rules require (rule 5 in the repository instructions). The Apache 2.0 statement came from the repository text in search, not verified from the licence file.

### Gaps
- No verified information on text-to-motion model status (the human has ruled it out); not researched.
- No quantitative comparison of video-to-motion tool accuracy from a primary benchmark; vendor claims only.

---

## 10. Crowds and many enemies: cheap variety

### Takeaway
For a hall brawl against a handful to a few dozen enemies, skeletal meshes with per-instance time offsets, play-rate scaling, mirrored clips and tint variation are enough; vertex animation textures or Mass are for hundreds to thousands.

### Cited Findings
- Per-instance random time offsets and colour randomisation in the shader give variety in vertex-animation-texture (VAT) crowds without CPU cost; Epic's MetaHuman crowd docs say more items per slot means more variety, and instance parameters (hair colour, clothing tint) can vary. — [forum: crowd setup using VAT](https://irc.pcper.com/unreal-engine-crowd-setup-using-vertex-animation-textures.html), [Epic: MetaHuman crowds](https://dev.epicgames.com/documentation/metahuman/create-metahuman-crowds-in-unreal-engine)
- Unreal's AnimToTexture plugin can scatter a static mesh with a VAT texture and a random animation per instance; one forum thread reports VAT meshes not animating when used with the Mass spawner (check before relying). — [forum: AnimToTexture tutorial](https://forums.unrealengine.com/t/community-tutorial-animtotexture-plugin-how-to-use-it-to-make-vertex-animation-textures-for-crowds/746648), [forum: Mass spawner and texture animation](https://forums.unrealengine.com/t/how-to-make-texture-animate-with-mass-spoawner/561579)

### Inferences
- Cheapest variety for near enemies (author knowledge, unverified here): random start time per enemy, play rate 0.9 to 1.1, a different clip order per enemy, mirror for a left-handed variant only if the held prop and any asymmetry (a scar, a holster) survive mirroring, a small scale and tint change. Cost: under 1 hour in C++.
- VAT and Mass are not worth adopting for a few dozen enemies on the last day.

### Gaps
- The Animation Sharing plugin was not found by search; Mass crowd animation (Mass Crowd, ISM crowds in 5.5 to 5.9) was not researched at primary-source level.
