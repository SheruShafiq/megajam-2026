# Pre-jam research digests (2026-11-11)

Gathered before the contest period by five Claude research subagents (web research only), briefed
and read by Claude Fable 5.2. Reference reading for the brainstorm; no game content. Numbers marked
"single source" come from one modder's datamine or one wiki. These are mechanics references only:
no names, terms or looks from these games go into ours (rule 4).

## 1. Parry systems

| Game | Parry window (60 fps) | Anti-mash | Source |
|---|---|---|---|
| Sekiro | 12f (200 ms) | each recent press shrinks it to ~4f, then 0; resets after 30f or a deflect | sekiroshadowsdietwice.wiki.fextralife.com/Deflection |
| Nine Sols | precise 8f (133 ms); imprecise 133-500 ms still parries, but half the hit becomes recoverable damage plus a 0.6 s root | 2nd whiffed press 6f, then 0 | ninesols.wiki.gg/wiki/Parry |
| Lies of P | 9.3f (155 ms), single source | 0.5 s lock after a non-perfect press | nexusmods.com/liesofp/mods/161 |
| Stellar Blade | 9f (150 ms); story mode 12f, single source | 0.4 s guard cooldown | nexusmods.com/stellarblade/mods/232 |
| Clair Obscur: Expedition 33 | 150 ms; story mode raised from 220 to 350 ms after launch | none found | nexusmods.com/clairobscurexpedition33/mods/28 |
| Street Fighter III: 3rd Strike | ground 10f, air 7f | 18-23f before another attempt | wiki.supercombo.gg (3rd Strike system) |
| Street Fighter 6 | 12f from frame 1; perfect = first 2f | 33f recovery, costs half a Drive bar | wiki.supercombo.gg (SF6 gauges) |
| ULTRAKILL | not published (punch about 0.35 s) | punch exhaustion | ultrakill.wiki.gg/wiki/Arms |

- **Too generous:** "The worst kind of parry is one that's too good": if everything is parryable,
  positioning stops mattering (gamedeveloper.com, "What goes into a good parry system"). Early Ghost
  of Tsushima combat collapsed into waiting to parry; the fix was letting offence open guards
  (blog.playstation.com/?p=344024).
- **Too strict:** Expedition 33's players struggled; story-mode window widened after launch
  (gamesradar.com, Sandfall sound designer).
- **Animation lag reads as input lag:** Stellar Blade's parry is active on press but its animation
  trails by about 0.5 s; players reported lag (automaton-media.com).
- **Resource from defence:** Nine Sols: every parry gives 1 Qi, spent 1-5 at a time on a delayed
  explosion (PC Gamer called it the game's masterstroke). Ghost of Tsushima: parry gives Resolve,
  which pays for healing and specials. ULTRAKILL: a parry heals fully. Stellar Blade: perfect parry
  fills skill energy. Wo Long: one gauge runs negative to positive; whiffs drain it.
- **Feedback on the frame:** 3rd Strike freezes both fighters 16f (267 ms), the attacker 2-4f longer.
  ULTRAKILL: 0.25 s freeze of game, sound and music plus a white flash (toggle). Smash Ultimate
  hitlag = floor(damage x 0.65 + 6) frames, capped at 30.
- **Telegraphs:** tune around a 0.3 s visual reaction; only a string's first hit must be reactable;
  in groups one enemy winds up while another attacks (Sucker Punch). Colour codes: one colour means
  parry, another means it cannot be parried (ULTRAKILL yellow/blue; Sekiro's red sign; Nine Sols
  crimson needs a charged counter). Expedition 33: a rising sound baked into the attack resolves on
  the hit at a consistent offset.
- **Inferences (the researcher's):** start at 12f with an outer band to about 300 ms that succeeds at
  a cost, then tighten. One anti-mash mechanism is enough. String openers need 0.4-0.5 s of visible
  wind-up. If healing is paid only by parries, struggling players starve: pay out on imprecise
  parries too.

## 2. Character-swap systems

- **Zenless Zone Zero:** swapping is free; swapping as an enemy attack flashes gold makes the incoming
  character parry (heavy stagger) with an optional follow-up, at a cost in assist points; a red flash
  only allows a dodge. When the active character is launched, a prompt brings the partner in attacking
  and invulnerable. The outgoing character's animation keeps playing, so both are on screen.
- **Wuthering Waves:** energy from attacks and dodges; swapping when full fires the outgoing
  character's exit move and the incoming one's entrance move. 1 s swap-back lockout per character.
  Swap mid-attack and the first attack still completes, the outgoing character invulnerable.
- **Genshin Impact:** 1 s swap cooldown, no entrance attack; the off-field character is mostly
  untouchable.
- **FF7 Remake/Rebirth:** one-button switch; partners stay on the field under AI, deliberately limited
  to basic attacks so the player has a reason to switch (lead battle designer).
- **Astral Chain:** both bodies at once; full manual control of the partner was prototyped and dropped
  as too hard; the partner cannot die, it runs on a gauge.
- **Fighting games:** the partner comes in from the screen edge already attacking; damage taken by an
  assist is recoverable.
- **Failure modes:** forced entrance cinematics (players switch them off; ZZZ added a toggle);
  swap-rotation metas where nobody uses normal attacks; a detached, irrelevant partner; cameras that
  lose the character.
- **Inferences:** near-free swap with about a 1 s per-character lockout; the outgoing character
  finishes their move; the incoming one arrives attacking and invulnerable; swap-as-parry needs a clear
  telegraph and a limited resource; the benched fighter should be unhurtable; keep the camera
  continuous; give each fighter a reach-based reason to be out.

## 3. Limited animation and impact

- **Arc System Works (Guilty Gear Xrd, 4gamer interviews and GDC 2015):** no interpolation; poses are
  built one by one "like clay animation". Holds vary per pose: one move runs 2F, 3F, 3F, 1F, 1F, 2F, 2F,
  3F, 4F at 60 fps. Only poses step: jump arcs, projectiles and input stay at 60 fps. Per-axis bone
  scaling: fists enlarged on punches, the arm stretched toward the camera instead of moving the camera.
  About 30% perspective / 70% orthographic projection. Effects are unlit meshes. Strive hitstop by
  attack level 0-4: 11/12/13/14/15 frames; counter hits 21/31.
- **Spider-Verse:** twos (about 12 images a second), no motion blur; animators went "in and out of
  being on twos in every moment". Smears "looked really good for one, maybe two frames".
- **Hitstop:** 2D fighters about 9/11/13 frames for light/medium/heavy. Celeste freezes 0.05 s on
  dash, 0.1 s on a launch. Nuclear Throne about 10-20 ms per hit. Screen shake as trauma squared with
  noise, rotation rather than translation in 3D (Eiserloh, GDC 2016).
- **Smears in 3D:** elongated in-betweens for 1-2 film frames (42-83 ms); Overwatch breaks the rig
  ("I just yanked his arm way out"); Unreal's Trail notify draws a ribbon between two sockets with a
  width curve.
- **Hand-drawn principles:** "even a frame of anticipation" helps readability, one frame of overshoot
  adds power, "silhouette is your main tool" (Skullgirls' lead animator). A punch reads faster "over 2
  frames than it does over 5"; hold the pose after a swing; block pose to pose (Game Anim).
- **Sound against picture:** viewers notice sound 45 ms early or 125 ms late (ITU-R BT.1359). Unreal
  Montage "Branching Point" notifies run with frame accuracy.
- **Flash safety:** no more than three flashes a second (WCAG 2.3.1).
- **Inferences:** a starting hitstop ladder of light 50 ms, heavy 100-130 ms, finisher 200-250 ms.
  Fire the sound on the contact frame, never earlier. Step only the poses; keep root motion,
  projectiles and camera at full rate. Drive pose, smear, flash, shake, sound and hitstop from one
  notify so they cannot drift.

## 4. Unreal 5.9 look and the NVIDIA award

- **DLSS:** NVIDIA's DLSS 4.5 plugin lists UE 5.5-5.8; NvRTX branches stop at 5.8; ACE at 5.7. (A
  parallel session then ported the plugin to 5.9; see DEVLOG.) DLSS 4.5's new model applies to
  Performance and Ultra Performance modes by default. Multi Frame Generation needs an RTX 50 card.
- **Outline:** Epic's TSR FAQ prefers outlines "inline on the geometry" so motion vectors carry them,
  at least one pixel thick; a post-process outline belongs at "Translucency After DOF" so the upscaler
  anti-aliases it. Fresnel rims "only work well on spherical objects" and sit inside the silhouette.
  Inverted hulls shrink with distance unless extruded in clip space. An outline material can go in a
  mesh's Overlay Material slot. Substrate has an Unlit BSDF.
- **Neon with Lumen:** emissive lights the scene but small bright emitters cause noise and get culled
  from the Lumen scene; pair the glowing tube with a rect light. MegaLights is production-ready since
  5.8 and works with volumetric fog. Reflection rays trace below roughness 0.4. Hardware ray tracing is
  the only mode that reflects skinned meshes. Bloom: weight the small stages for fine highlights.
- **UE 5.9 Preview:** "should be considered as unstable until the final release". New: animation
  notifies with Play Sound and Play Niagara handlers; Lumen World Cache (needs hardware ray tracing);
  order-independent translucency. Known issues: scripted Blueprint root swaps can crash the editor;
  incremental packaging with `-NoCleanStage` can ship stale content; new projects have the Toolset
  plugins off.

## 5. Partner tools

- **fal** (key in `FAL_KEY`, `tools/fal.py`): sound effects `elevenlabs/sound-effects/v3` ($0.002/s,
  30 s max, loop flag), `mirelo-ai/sfx2.0/text-to-audio`; music `google/lyria-3.5` ($0.10 a track),
  `elevenlabs/music/v2.5` ($0.60/min, instrumental flag); video-to-audio
  `mirelo-ai/sfx2.0/video-to-audio`, `sonilo/v1.1/video-to-sound-effects` ($0.009/s); tileable PBR
  material sets `fal-ai/patina/material` ($0.08 at 1024); image-to-3D `fal-ai/trellis-2`,
  `fal-ai/hyper3d/rodin/v2.5` ($0.40). `fal-ai/mmaudio-v2` is tagged commercial by fal but its
  authors license the weights non-commercial: avoid.
- **Meshy** (CLI `meshy`): textured model 30 credits, rig 5, animation 3; rig offers a
  `ue5_mannequin` skeleton template; GLB/FBX; paid plan outputs are user-owned.
- **Hyper3D Rodin** (CLI `hyper3d`): 0.5 credits per Gen-2.5 generation; rigging 0.5 credits with
  `export_skeleton_type: ue5` (89 bones, centimetres, Z up, FBX). Listing Rodin under "Tools you used"
  is the condition for the $10,000 pool.
- **Tripo:** jam credits appear to sit in the web app, not the API or CLI.
- **PBRgen:** browser only; exports colour, normal, roughness, metal, displacement maps.
- **WeLoveIndies:** per-project licence; asks non-commercial releases to show its trailer in the
  opening credits, which collides with the jam's no-third-party-logos rule. Sourced assets are not
  scored anyway (rule 15c).
- **MakeHuman / MPFB:** base mesh, targets, rigs and poses are CC0 1.0 (github.com/makehumancommunity/
  mpfb2, LICENSE.md, section C); exports are "your data"; third-party asset packs carry their own
  licences.
- **Unreal 5.9:** "Retarget Animation Assets" auto-builds a retargeter between common biped skeletons.
