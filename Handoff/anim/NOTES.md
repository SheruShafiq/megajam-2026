# Animation hand-off: notes for the dev log

Work by the second Claude session (Claude Opus 5.5, in Claude Code), 2026-11-12 from 15:23 local,
at the lead session's request after the human called the held poses "god awful". Nothing here was
committed by this session; the lead copies it in, checks it in the packaged build and commits.

## Stage 2: the sword (research and one test clip; waiting for the lead's choice)

**What can make motion, and what it costs** (prices from each tool's own page or catalogue, 2026-11-12):
| Route | What it gives | Cost | Scores? |
|---|---|---|---|
| Meshy text-to-motion | A new clip from a sentence, 2-10 s; `swift` gives BVH, `prime` gives FBX | 3 credits (swift), 10 (prime) | Yes: AI-generated, not a sourced asset |
| Meshy animation library + `animate` | 154 fighting clips incl. "Right-hand Sword Slash", "Thrust Slash", "Charged Slash", "Sword Parry", "Combat Idle", falls; applied to a Meshy-rigged mesh | 5 to rig, 3 per clip | No: a stock library, so a sourced asset |
| Rodin rigging presets | 114 human clips on our own `human_UE` skeleton. No one-handed sword. Has "Dying: kneeling down, then falling forward", "Standing death: hit from behind, falling down", "Receiving an uppercut, staggering back" | 0.5 per rigging job (up to 10 clips) | No: stock library |
| Tripo | Animate presets | API balance is 0 | - |
| fal | No text-to-motion model found in its catalogue | - | - |
| Keyframes by script (our poses, `tools/pose`) | Exactly timed blows from the poses that exist, with real in-betweens | 0 | Yes: made by us |

**Test clip (the one paid call so far).**
| Date (local) | Tool | What for (place in the game) | Prompt | Cost | Balance left |
|---|---|---|---|---|---|
| 2026-11-12 15:52 | Meshy text-to-motion, `swift`, 3.5 s | The enemy's heavy overhead blow with the long wind-up (`FACAttack` heavy, 1.25 s) in the first duel | "A person holding a one-handed sword in the right hand stands in a fighting guard, then slowly lifts the sword high above the head with the arm raised for a full second, holds it there, then brings it down in one fast heavy overhead cut straight ahead, and settles back into the guard." | 3 credits | 1,097 of 1,100 |
Task `01a1d03e-86c8-7114-83ef-fc6309b09484`; the BVH is kept in `D:\t\gen\meshy_t2m_heavy` (not in the repo yet).

What came back (`sheets/Accused_T2M_Heavy.png`, and the stick-figure timing sheet from `scripts/bvh_sheet.py`):
- The pipeline works: BVH to GLB with a stick body (`scripts/bvh_to_glb.py`), into Unreal, the engine's
  automatic IK Rig recognised the generated skeleton (78 bones, 20 chains), retargeted onto the accused with
  feet within 1 cm of rest height.
- The wind-up reads from the front: the right arm goes high at 1.2 s and holds there to 2.4 s.
- The blow does not: the hand comes down at 1.4 m/s at its fastest, over 0.8 s, and stops at chest height.
  It reads as lowering an arm, not a cut. The guard is a boxer's (fists), the raised hand is open, and the
  left foot kicks out sideways for no reason at 1.0 s. It would need retiming and a hand-grip pose on top.

### The test the lead asked for: our keyframed heavy blow against one stock library slash
Sheet: `sheets/compare_heavy_keyframed_vs_library.png`, both clips on the wife with her sword at the game's
grip, from the game camera's place (3.4 m behind the accused, 1 m to his right, 35 cm above his shoulder,
70 degree lens), each frame cropped to the middle of that view. Times from `scripts/ue_handtrack.py`.

| Clip | How made | t_raised | t_land | Hand at its fastest |
|---|---|---|---|---|
| `A_Heavy` | ours: `scripts/make_moves.py` from `fighter.json` (E_Guard, E_HeavyWindup, E_HeavyTell, E_HeavyStrike) | 1.03 s | 1.23 s | 22.6 m/s |
| `A_Lib_SwordSlash` | Meshy library action 219 "Right-hand Sword Slash" on a Meshy rig of the wife, retargeted | 0.33 s | 0.72 s | 13.0 m/s |

**Verdict, plainly: ours reads as a puppet in the blow; the library clip reads as a sword fight.**
- Ours: the wind-up is the best frame of either clip, tall and clear, the blade straight up over her head
  for half a second. Then it fails. The strike pose was authored for the side camera; seen from the front
  the blend from "arms up" to "crouched forward" reads as ducking, and the blade vanishes behind her body
  at the very frame it lands. Fast, exactly timed, and not a blow.
- Library: crouched start (odd), but the whole body drives the cut, the blade stays in view across the
  swing, and it follows through to a raised finish. It is a diagonal slash, not an overhead heavy.
- Following the lead's rule (do not polish a loser): blows from the library, logged as sourced; keyframes
  only where timing must be exact and the camera does not punish it.

Paid calls for this test:
| Date (local) | Tool | What for (place in the game) | Input | Cost | Balance left |
|---|---|---|---|---|---|
| 2026-11-12 15:57 | Meshy rigging | The wife's body as a Meshy rig, so library sword clips can be applied (the comparison clip; reused for every later library clip) | `Handoff/anim/bodies/wife_ue.glb`, height 1.66 m; task `01a1d043-7712-7376-9ab2-c80b17a5f6dc` | 5 credits | 1,092 |
| 2026-11-12 15:58 | Meshy animate | The stock slash for the comparison with our heavy blow | library action 219 "Right-hand Sword Slash", 30 fps; task `01a1d043-f515-7155-9dd2-aa3fcb76735e` | 3 credits | 1,089 |
Meshy's GLB of an animated rig arrives in Unreal at one hundredth scale (the mesh 1.66 cm tall); its FBX
arrives right. The automatic IK Rig takes only one of Meshy's three spine bones; `retarget.py` now accepts
chain fixes (`source_chain_fixes`, here `Spine: Spine02 > Spine`).

### Foot strikes in the locomotion clips (for the lead's foot sync)
A strike is where the foot stops swinging forward relative to the hips and starts carrying the body
(`scripts/ue_footstrikes.py`, 120 samples a second). Fractions of the clip; the same on every body.
| Clip | Length | Left foot | Right foot | Full cycles |
|---|---|---|---|---|
| `A_Walk_F` | 1.500 s | 0.367, 0.872 | 0.128, 0.628 | 2 |
| `A_Walk_B` | 2.133 s | 0.105, 0.414, 0.738 | 0.250, 0.582, 0.926 | 3 |
| `A_Walk_L` | 1.533 s | 0.131, 0.661 | 0.410, 0.907 | 2 |
| `A_Walk_R` | 1.533 s | 0.126, 0.650 | 0.399, 0.880 | 2 |
| `A_Jog_F` | 1.767 s | 0.284, 0.611, 0.948 | 0.128, 0.450, 0.773 | 3 |
| `A_Jog_B` | 1.500 s | 0.061, 0.406, 0.739 | 0.233, 0.567, 0.900 | 3 |
| `A_Jog_L` | 1.533 s | 0.240, 0.563, 0.907 | 0.087, 0.404, 0.732 | 3 |
| `A_Jog_R` | 1.733 s | 0.106, 0.447, 0.774 | 0.274, 0.601, 0.938 | 3 |
| `A_Stroll_F` | 1.000 s | 0.750 | 0.225 | 1 |

## Stage 1b: the trousers no longer web between the legs (done)

**Picture.** `sheets/skin_fix_before_after_walk_0.6s.png`: the accused, the wife and the brother in the same
walk frame (0.6 s, same camera), before on the left, after on the right. Full sheets after the fix:
`sheets/<Body>_Walk_F.png` and `_Jog_F.png`; the old ones are in `sheets/before_skin_fix/`.

**The cause was not where it looked.** `scripts/leg_report.py` measured each body below the crotch. Very few
faces bridge the legs (0 to 5 below the top 10 cm, only at the crotch itself; nothing had to be cut). The real
fault: Rodin's rig gives skin weight to bones that do not deform. On the wife, the shins took 23% of their
weight from `ik_foot_root`, the thighs 16% from `root`, the hands 8-9% from `ik_hand_*`. Animation leaves
those helper bones where they are, so that share of every leg vertex stays behind as the leg swings: a skirt.
About 2,200 to 2,450 vertices' worth of weight sat on helper bones in each body (some 13% of all weight).

**The fix: `scripts/prep_body_v2.py`** (a copy of `AsCharged/Scripts/blender/prep_body.py`; the original is
untouched). Two changes, both in the weight-cleaning block, nothing else:
1. New rule 0: no vertex takes weight from `root` or any `ik_*` bone. A vertex left with no weight goes to
   the nearest deforming bone (the old script gave it to the pelvis).
2. Rule 1 (no weight from the other leg) now measures sides from the line midway between the two thigh bones,
   not from x = 0. The accused's thighs sit at +10.9 and -7.3 cm, so x = 0 was 1.8 cm off his centre.
After it, below the upper thigh no leg vertex takes more than 5% from any bone but its own leg (before: 17 to
29% on average). Hands lose their `ik_hand_*` weight too, so they should hold shape better in the pistol
clips; not photographed separately.

Same command as before; the outputs are in `bodies/`:
`blender --background --python Handoff/anim/scripts/prep_body_v2.py -- <rigged_base_basic_pbr.fbx> <out.glb> --height <h> --diffuse <rigged_texture_diffuse.png>`
with heights accused 1.80, wife 1.66, brother 1.82, faceless 1.78. Checked first that the original script
rebuilds the game's `accused_ue.glb` byte for byte from Rodin's FBX, so the only difference is the weights.

**Bringing them into the game (proven, not assumed).** Bones and their rest pose are unchanged, so the meshes
can be re-imported over the old ones with the same call `import_assets.py` uses:
- Saving only the mesh afterwards (`scripts/reimport_bodies.py`, the default): each `SK_<Body>_Skeleton.uasset`
  stays byte-identical. Checked on all four in the probe.
- But the import marks the skeleton as changed in memory, so the next folder save (`import_assets.py` saves
  the folder; `save_all.py` saves `/Game/Characters` when dirty) rewrites the skeleton files, and their bytes
  change. That is harmless, shown in a clean copy of the game's characters (`D:\t\AnimCheck`): fingerprint of
  all four skeletons (68 bones, reference pose) and of all 64 animations that use them (the 60 clips and the
  four `A_<Body>_Poses` libraries, ten bones at five times each) before the re-import, then re-import with a
  folder save, close and reopen the editor, fingerprint again: same bones, same reference pose, all 64
  identical, largest difference 0.000 cm.
- Safest route, with the game's editor open on its port (`UE_MCP_URL=http://127.0.0.1:18059/mcp`):
  `python Handoff/anim/scripts/reimport_bodies.py --content AsCharged/Content --glb-dir Handoff/anim/bodies`
  (mesh-only save; it prints whether each skeleton file stayed identical). Or point `import_assets.py`'s
  `BODIES` at `Handoff/anim/bodies/*.glb`: also safe, the skeleton files just get new bytes.
- To keep the source of truth honest, the corrected GLBs belong where `import_assets.py` reads from (or
  `prep_body.py` gets the two changes). That is the lead's call; nothing in `generated/` was touched.

**A slower walk.** All of the newer template's walks run at 300 to 325 cm/s (unarmed, pistol, rifle). The older
template pack (`TemplateResources/High/Mannequin`, the UE4 mannequin's `ThirdPersonWalk`) walks at about
210 cm/s on the accused (199 on the wife), measured from the planted foot. Retargeted onto all four bodies as
`A_Stroll_F` (1.0 s cycle, in place, no root motion, root not locked). Forward only: that pack has no
backward or sideways walk. Sheet: `sheets/Accused_Stroll_F.png`. Same licence as the rest of Stage 1.

## Stage 1: the engine's own motion on our bodies (done)

**What it is.** Fifteen clips, retargeted from the mannequin animations that ship with Unreal Engine 5.9
onto each of the four bodies (60 assets, 6.5 MB per body): idle; walk forward, back, left, right; jog the
same four ways; pistol aim (idle) and pistol fire; a light and a heavy hit reaction; two deaths.

| Clip | From (engine template) | Length |
|---|---|---|
| `A_Idle` | `Unarmed/MM_Idle` | 7.57 s |
| `A_Walk_F/B/L/R` | `Unarmed/Walk/MF_Unarmed_Walk_Fwd/Bwd/Left/Right` | 1.50 / 2.13 / 1.53 / 1.53 s |
| `A_Jog_F/B/L/R` | `Unarmed/Jog/MF_Unarmed_Jog_Fwd/Bwd/Left/Right` | 1.77 / 1.50 / 1.53 / 1.73 s |
| `A_Pistol_Aim` | `Pistol/MF_Pistol_Idle_ADS` | 9.03 s |
| `A_Pistol_Fire` | `Pistol/MM_Pistol_Fire` | 0.67 s |
| `A_Hit_Light` | `Rifle/HitReact/MM_HitReact_Front_Lgt_01` | 0.70 s |
| `A_Hit_Heavy` | `Rifle/HitReact/MM_HitReact_Front_Hvy_01` | 0.80 s |
| `A_Death_A` | `Death/MM_Death_Back_01` (hit from behind: lurches forward) | 1.10 s |
| `A_Death_B` | `Death/MM_Death_Front_01` (hit from the front: buckles back) | 1.10 s |

**Where.** `Handoff/anim/Content/Anim/<Body>/A_<Clip>.uasset` for Accused, Wife, Brother, Faceless.
Install with `.\Handoff\anim\install.ps1` (copies into `AsCharged/Content/Anim/...`; the asset paths are
`/Game/Anim/<Body>/A_<Clip>`).

**How it was made.**
- A throwaway project `D:\t\AnimProbe` (own MCP port 18079, never the game's editor) holds a byte-copy of
  `AsCharged/Content/Characters` and the engine's template mannequin pack at `/Game/Characters/Mannequins`.
- `scripts/retarget.py` (editor Python) builds an IK Rig for the mannequin and for the body with the
  engine's automatic characterisation (both matched a known biped template: 21 chains mapped, pelvis as
  root), a Retargeter with the default op stack (pelvis motion, FK chains, IK, root motion, curves),
  aligns the body's chains to the mannequin's rest pose, and batch-retargets the clips. One command per body.
- `scripts/shoot.py` photographs each clip side-on and from the front at six times and measures it
  (`scripts/ue_measure.py`). Contact sheets: `sheets/<Body>_<Clip>.png`, numbers in the `.json` beside each.

**Checks (looked at the frames, and measured).**
- Feet on the ground: the lowest foot bone stays within about 2 cm of its rest height in idle, walks,
  pistol and hits (accused: rest 4.7 cm, walks 3.6 to 5.0 cm). Jogs lift both feet in flight, as they should.
- Hands never inside the hips: the closest hand to pelvis or thigh is 17 to 24 cm in every clip.
- Numbers follow the source: the retargeted walk's pelvis dips and arm swing match the mannequin's within
  a few cm, scaled to each body's height (the wife's root travels 430 cm per walk cycle, the accused's 470).
- Copy-back proven, not assumed: a second clean project (`D:\t\AnimCheck`) got only a fresh byte-copy of
  `AsCharged/Content/Characters` and the 60 copied clip files. All 60 loaded, each pointed at its own body's
  skeleton, each evaluated, and the log had no warnings. The clips depend on nothing else (no mannequin,
  no IK assets): only `SK_<Body>` and `SK_<Body>_Skeleton` plus engine settings. The probe left the cast's
  skeleton files byte-identical to the game's.

**One set for all four, or one each?** One each. The four skeletons are separate assets (same 68 bone
names), and a clip belongs to one skeleton. Sharing would need "compatible skeletons" set on the game's
skeleton assets plus per-bone translation settings so the wife does not get the accused's bone lengths;
that edits the cast's assets for a saving of 20 MB of editor files. Retargeting per body is one command and
gives each body its own proportions.

**Things the runtime needs to know.**
- Locomotion clips carry root motion and are root-locked (`EnableRootMotion` and `ForceRootLock` on, as in
  the source): they play in place. Their travel speed, from the root bone, for matching play rate to the
  capsule's speed (accused / wife): walk forward 314 / 287 cm/s, back 315 / 288, left and right 314 / 287;
  jog forward 626 / 573, back 627 / 574, left 629 / 575, right 628 / 575. The template's "walk" is brisk.
- The two deaths are NOT root-locked and move the body 1.3 to 2 m. Lock the root (or take root motion)
  before using them.
- **None of the engine's six deaths reaches the floor.** They are 0.9 to 1.1 s long and end bent over or
  half-fallen (pelvis still at 83 to 88 cm): the template hands over to a ragdoll there. The bodies were
  imported without physics assets, so there is no ragdoll yet. A full fall to the floor comes in Stage 2.
- The Rodin skin weights showed in motion: the trousers stretched like a skirt between the legs at full
  stride. Fixed in Stage 1b above.
- The pistol clips expect the gun in `hand_r`; the aim clip holds both hands forward at shoulder height.

**Sourced assets (earn no score; list them).** All fifteen source clips are Epic Games' template content
shipped with Unreal Engine 5.9 (`Templates/TemplateResources/High/Characters/Content/Mannequins/Anims`),
used under the Unreal Engine EULA, which covers content supplied with the engine for use in products made
with it. Nothing was downloaded. Suggested row for "Sourced assets":
`| Mannequin animations (idle, walk, jog, pistol, hit reactions, deaths), retargeted to our bodies | Unreal Engine 5.9 template content (Epic Games), on disk with the engine | Unreal Engine EULA | Locomotion, pistol, hits and deaths of all four bodies |`

**Tools.** Unreal Engine 5.9 IK Rig and IK Retargeter (driven by editor Python through the editor's MCP),
ImageMagick for the contact sheets. No paid calls; no budget spent.

**Problems on the way.** The first photographs showed the body lying on the floor: Unreal's Python
`Rotator(a, b, c)` takes roll, pitch, yaw in that order, so the stage turned the actor 90 degrees in pitch.
A scratch file named `inspect.py` next to the scripts shadowed Python's own module and broke the shot
script; deleted. The game's editor was never opened or touched.
