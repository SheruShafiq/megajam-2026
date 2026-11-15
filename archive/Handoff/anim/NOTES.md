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

### The blows: library clips on the wife (done for her; other bodies wait on a licence decision)

**Licence, read before spending (Meshy Terms of Service, www.meshy.ai/terms-of-use, read 2026-11-12).**
- 2.3: the Service provides "animations, character rigs, precomputed textures, or other assets for you to
  combine with your Customer Input" ("Service Assets"). The animation library is that.
- 3.1: Meshy grants a "non-exclusive, royalty-free, worldwide license to reproduce, distribute, and otherwise
  use and display Service Assets", "solely to the extent incorporated into and necessary for Customer to use
  and otherwise exploit the Customer Output".
- 3.2: customers "on a paid Meshy plan own their Customer Output". This account is on a paid plan
  (text-to-motion, which needs one, ran).
- 2.6: no use of outputs to train competing AI models. Nothing on games specifically.
Reading: a library clip applied by Meshy to a Meshy rig of the wife is Customer Output with the Service
Asset incorporated, ours to ship in the game on her. That is clear. Moving the same motion onto the faceless
or the accused is a reading, not something the terms say, because the licence is tied to the output it
came in. So each body that uses a library clip got its own Meshy rig and its own copy (below).

**What was bought** (all on the wife's Meshy rig, `01a1d043-7712-7376-9ab2-c80b17a5f6dc`):
| Date (local) | Tool | What for | Input | Cost | Balance left |
|---|---|---|---|---|---|
| 16:06 | Meshy animate, 6 library actions | candidates for the four attack kinds and the parried stagger | 240 Thrust Slash, 242 Charged Slash, 237 Charged Axe Chop, 97 Left Slash, 148 Sword Parry Backward, 102 Sword Judgment; task `01a1d04b-9da1-70fb-a126-0c613912f11e` | 18 credits | 1,059 |
Blows total: 26 credits (rig 5, the comparison slash 3, these 18), under the lead's ceiling of 30.

**Chosen** (sheets: `sheets/library_blows_wife.png` all seven candidates, `sheets/library_blows_wife_picks.png`
the five picks with the impact frame at the blade's fastest instant). Times from `scripts/ue_handtrack.py`:
t_raised is the top of the wind-up; t_land is the instant the blade moves fastest, where it passes the target.
| Asset (`/Game/Anim/Wife/`) | Kind | From library | Length | t_raised | t_land | Blade visible at t_land, player's camera |
|---|---|---|---|---|---|---|
| `A_Atk_Cut` | K::Cut | 219 Right-hand Sword Slash | 1.50 s | 0.33 s | 0.52 s | No: foreshortened toward the camera at that frame; plain at 0.39 and again at 0.67 |
| `A_Atk_Sweep` | K::Sweep | 97 Left Slash | 3.17 s | 0.48 s | 0.73 s | No at that frame; a level blade across her body at 0.56 and 0.88 |
| `A_Atk_Thrust` | K::Thrust | 240 Thrust Slash | 3.00 s | 0.50 s | 0.72 s | No: pointed straight at the camera through the whole thrust; reads as her arm reaching |
| `A_Atk_Heavy` | K::Heavy | 102 Sword Judgment | 4.33 s | 0.83 s | 0.98 s | Yes: big and bright, diagonal; the wind-up holds the blade flat over her head |
| `A_Atk_Parried` | stagger when her blow is parried | 148 Sword Parry Backward | 1.33 s | (0.17) | (0.28) | Yes, held up at her left throughout |
**The faceless and the accused, done the clean way** (the human chose it on 2026-11-12, about 16:45: pay for a
Meshy rig of each body so every shipped clip is that body's own Meshy output, not the wife's motion copied):
| Date (local) | Tool | What for | Input | Cost | Balance left |
|---|---|---|---|---|---|
| ~16:46 | Meshy rigging | the faceless figures' attacks in the last charge | `bodies/faceless_ue.glb`, 1.78 m; task `01a1d071-ee82-7282-b81d-465bf40a4d6a` | 5 | 1,051 |
| ~16:47 | Meshy rigging | the accused's riposte | `bodies/accused_ue.glb`, 1.80 m; task `01a1d072-4dbd-77a5-b176-c16712bea048` | 5 | 1,046 |
| ~16:48 | Meshy animate, 5 actions | the faceless: cut, sweep, thrust, heavy, parried | 219, 97, 240, 102, 148; task `01a1d072-ab67-717f-804d-f3d51b74ee27` | 15 | 1,031 |
| ~16:50 | Meshy animate, 1 action | the accused's riposte | 219 Right-hand Sword Slash; task `01a1d074-4e9b-72ca-8f3d-e200d9409e33` | 3 | 1,028 |
Blows grand total: 54 credits (26 for the wife, 28 here). Over the lead's ceiling of 30 by 24, on the human's yes.

Faceless timings (`/Game/Anim/Faceless/`, same names as the wife's; sheet `sheets/library_blows_faceless.png`):
| Asset | t_raised | t_land | Blade at t_land |
|---|---|---|---|
| `A_Atk_Cut` | 0.35 s | 0.52 s | a short piece, at the edge of her body |
| `A_Atk_Sweep` | 0.48 s | 0.73 s | no (first swing; use this one). The clip has a second swing, raised 1.18 s, fastest 1.35 s, weaker |
| `A_Atk_Thrust` | 0.50 s | 0.72 s | no, pointed at the camera |
| `A_Atk_Heavy` | 0.83 s | 0.98 s | yes, pointing down. On this rig the blade hangs down in the wind-up instead of lying flat over the head: the wrist differs per Meshy rig |
| `A_Atk_Parried` | (0.17) | (0.28) | yes |
The faceless figures are dark grey; the dark blade on them reads less than on the wife at any frame.
`/Game/Anim/Accused/A_Atk_Riposte`: 1.50 s, raised 0.33 s, fastest 0.52 s (the same slash as the cut).
Not yet photographed on the accused himself: the last row of `library_blows_faceless.png` plays it on the
faceless body by mistake, so ignore that row.

Rejected: 242 Charged Slash (hand never above 1.04 m, blade hidden at the hit), 237 Charged Axe Chop
(a 7.7 s clip with 4 s of preamble; blade lost at the hit).
Caution: where the blade points depends on the grip. These frames use `ACGripRight`; the library animators
held the sword their own way, so a blade foreshortened here may read differently with a corrected wrist.
Clip lengths include idle before and after; the runtime's stretch to t_land covers the front, the tail can
be cut wherever the body is back at guard.

**Sourced-asset row for the dev log:**
`| Sword attack animations (cut, sweep, thrust, heavy, parried stagger, riposte) | Meshy animation library (actions 219, 97, 240, 102, 148), applied by Meshy to a Meshy rig of each body that uses them (wife, faceless, accused) and retargeted to that same body | Meshy Terms of Service 2.3 and 3.1 (Service Assets: royalty-free, distributable as part of our paid-plan output) | The wife's and the faceless figures' attacks; the accused's riposte |`

### Generated body moves (Meshy text-to-motion, AI-generated: ours, scored)
| Date (local) | Prompt (short) | Mode | Cost | Balance left | Kept? |
|---|---|---|---|---|---|
| 16:03 | plead on both knees, open hands raised (full prompt in `t2m_organic.json`) | swift, 4.0 s | 3 | 1,086 | No: kneels, but the arms fly up and out like a surrender |
| 16:03 | staggers two steps back, recovers | swift, 2.0 s | 3 | 1,083 | Yes |
| 16:04 | legs give way, to the knees, then face down | swift, 3.5 s | 3 | 1,080 | Yes |
| 16:04 | hit in the chest, falls flat on the back | swift, 3.0 s | 3 | 1,077 | Yes |
| 16:10 | "A woman stands still, then slowly sinks down onto both knees, presses her two palms together in front of her chest as if begging, bows her head slightly toward the person in front of her, and stays kneeling with the hands joined." | swift, 4.0 s | 3 | 1,056 | Yes (sinks to one knee, hands joined before her face, head bowed) |
Organic total 15 of the ceiling of 60 (the balances above also include the blow purchases between them).
None moved up to `prime`: every keeper reads clearly at `swift`.

| Asset | On | Length | What it shows | Body travel (no root motion) |
|---|---|---|---|---|
| `A_Plead` | Wife | 3.97 s | standing, reaches out, kneels by 1.9 s, hands joined, head bowed | hips end 29 cm back, at 50 cm |
| `A_Stagger` | Wife, Accused | 1.97 s | knocked back two steps, arms out, recovers to stand | hips move 1.5 m back |
| `A_Fall_Knees` | Wife, Faceless | 3.47 s | on the knees at 1.2 s, face down by 1.7 s, still | hips end about 1 m forward, at 8 cm |
| `A_Fall_Back` | Brother, Faceless | 2.97 s | stumbles back, flat on the back by 1.5 s | hips end about 1.1 m back, at 6 cm |
Sheets: `sheets/<Body>_Gen_*.png`. These clips move the hips, not the root: the capsule stays where it was,
so either lock the body's place at the end or move the capsule with the hips.
Text-to-motion output is Customer Output owned on a paid plan (Terms 3.2), so these may go on any body.

### The sword move-set, bought (18:00-18:10 local; retargeting and measurements wait for the lead's word)
Chosen by eye from the library's preview animations (downloaded to `D:\t\gen\meshy_previews`, strips in
`D:\t\gen\meshy_strips`; lengths below are from the previews' frame timing, which matched the clips already bought).
| For | Action | Name | Preview length | Why this one |
|---|---|---|---|---|
| accused, wife, faceless | 89 | Combat Stance ("Combat Idel") | 1.73 s | the only sword stance; loops; the left arm is held up as if carrying a shield |
| accused | 147 | Sword Parry | 1.84 s | a near-still hold, blade raised at the right shoulder: the held guard and the drawn-sword parry in one |
| accused | 149 | Two-handed Parry | 1.36 s | a near-still hold, both hands before the chest: the sheathed sword across the body |
| accused | 148 | Sword Parry Backward | 1.36 s | the block hit: gives ground, blade visible (owned already for the wife and the faceless) |
| accused | 156 | Stand Dodge | 1.44 s | a lean aside and back to stance; mirror it for the other side |
| accused | 543 | Step Back | 0.92 s | a short guarded step back |
| accused, wife, faceless | 178 | Hit Reaction | 1.64 s | a light recoil and recovery |
| accused | 175 | Face Punch Reaction 1 | 4.39 s | the heavy hit: the head snaps, he staggers and recovers |
| accused | 97, 240 | Left Slash, Thrust Slash | 3.23, 2.92 s | the light chain with 219 (owned): Right-hand Sword Slash, Left Slash, Thrust |
| accused | 102 | Sword Judgment | 4.43 s | the heavy |
Not taken: Block1 to Block10 (138-146) are boxing guards with fists, wrong for a sword; the ready-made combos 92 and
105 are sword-and-shield; Weapon Combo 2 (241) is unarmed. No true sideways strafe exists in the library.
| Time (local) | Meshy animate | Rig | Actions | Cost | Balance after |
|---|---|---|---|---|---|
| ~18:05 | accused, request 1 | `01a1d072-4dbd-77a5-b176-c16712bea048` | 89, 147, 148, 149, 156, 543, 178, 175, 97, 240 | 30 | 998 |
| ~18:06 | accused, request 2 | same | 102 | 3 | 995 |
| ~18:07 | wife | `01a1d043-7712-7376-9ab2-c80b17a5f6dc` | 89, 178 | 6 | 989 |
| ~18:08 | faceless | `01a1d071-ee82-7282-b81d-465bf40a4d6a` | 89, 178 | 6 | 983 |
Total 45 credits of the lead's ceiling of 60. Task ids in `meshy_moveset_log.jsonl`; files in `D:\t\gen\moveset_*`.
Caution: these were applied to the current accused's Meshy rig. If attempt 2 of the art test becomes the accused,
the clean licence route is a Meshy rig of that body (5 credits) and the same 11 actions on it (33 credits).

### The move-set, retargeted and measured (2026-11-12, 18:10-19:30 local)
**Root bone at hip height, fixed.** Every Meshy-library clip came through retargeting with the root bone at 72-95 cm
(34 clips: the accused's move-set, Wife `A_Lib_*`, Wife and Faceless `A_Atk_*`, `A_Atk_Parried`, `A_Stance`,
`A_Hit_Front`). Rewritten with the root on the floor and every other bone where it was
(`scripts/mirror_clip.py --no-mirror --root-floor`); `scripts/ue_root_height.py` now finds none off the floor.
`A_Hit_Front` (accused, wife, faceless) also plays on the spot (`--in-place`): its source carried the body 84-92 cm
sideways. `mirror_clip.py` also bakes left-right mirrors and cuts (`--from-s/--to-s`).
| Body | Clip | Length | Measured |
|---|---|---|---|
| Accused | Dodge_R (156) | 1.40 s | pelvis 12.3 cm to his right, clear (80 %) at 0.42 s, seam 0.2 cm |
| Accused | Dodge_L (mirror bake) | 1.40 s | 12.3 cm to his left, clear at 0.42 s |
| Accused | Dodge_B (543) | 0.87 s | root and pelvis 48.0 cm straight back, 80 % by 0.13 s, seam 0.9 cm |
| Accused | Guard_Hit (148) | 1.33 s | impact (pelvis fastest) 0.23 s |
| Accused | Hit_Front (178) | 1.63 s | in place now |
| Accused | Hit_Hard (175) | 4.50 s | root still, pelvis sways 9 cm |
| Brother | Dodge_R (156), Dodge_L (mirror), Dodge_B (543) | 1.40, 1.40, 0.87 s | 11.5 cm aside, clear at 0.42 s; back 44.8 cm |
| Accused | Reload (170 "Standing Reload") | 3.30 s | gun hand still at the chest; the left hand leaves the gun at 0.6 s, low at his left side 0.9-1.35 s (the magazine), in at about 1.5 s, up over the gun 1.8-2.1 s (the slide), back on the gun by 2.55 s |
| Faceless | Gavel_Strike (text-to-motion, cut 0.60-1.85 s of `A_Gen_Gavel`) | 1.25 s | seated (pelvis 43-44 cm, feet still); hand top 0.72 s, fastest 2.6 m/s at 0.99 s, **impact 1.16 s**; ends 5 cm above its start |

| Time (local) | Meshy | What for | Task | Cost | Balance |
|---|---|---|---|---|---|
| 18:27 | text-to-motion swift 2 s | the judge's gavel strike | `01a1d0ca-f0f9-752d-98ba-9b8bedb24635` | 3 | 980 |
| 18:30 | rigging, the brother (1.82 m) | his steps for the roof duel | `01a1d0cf-8ad0-7281-a742-5fc33c97b559` | 5 | 975 |
| 18:31 | animate 156, 543 on the brother | his steps | `01a1d0cf-ffbe-760e-8cc5-19fcce6c8753` | 6 | 969 |
| 18:32 | animate 170 on the accused | the reload, one attempt | `01a1d0d0-ba24-77d1-93fe-2ef1f1c2baf8` | 3 | 966 |
Approved by the lead (14 credits; the wife's steps and reload, 9 more, wait for the human's word on pistols).
The gavel prompt: "A judge sits upright on a chair behind a desk holding a small wooden gavel in the right hand
resting on the desk. He lifts the gavel up to shoulder height, then brings it down once firmly onto the desk, then
rests the hand back where it started. The legs and hips stay seated and still." Sheets: `sheets/Faceless_Gen_Gavel.png`,
`sheets/Accused_Reload.png`. Licence as before: library clips on each body's own Meshy rig (Terms 2.3, 3.1);
text-to-motion is owned Customer Output (3.2).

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

### The wife v2: the human's own model rigged on the game skeleton (2026-11-12, 20:45-22:30 local)
Delivered: `bodies/wife_v2_ue.glb` (not installed), proof sheet `sheets/wife_v2_rig.png`, the rig report
`bodies/wife_v2_ue_rig_report.json` and the joint landmarks `bodies/wife_v2_landmarks.json`.
- **Which model.** The human gave two Tripo models; model 2 (`Handoff/characters_in/wife_v2/wife_tripo_v2.glb`, 11,289
  triangles, one 4K colour texture) was chosen: no painted rim lines (the outline goes in the material), flat feet
  (model 1's are pointed, they would tiptoe in every clip), five clean separate fingers, a cleaner mask face with crisp
  white eyes. Smooth-subdivided once to 67,734 triangles (`scripts/body_base.py`, 1.70 m), after welding the 5,116
  vertices glTF splits along texture seams (unwelded, the subdivision creased every seam and bone heat failed).
- **Skeleton.** The wife's 68 bones (human_UE names and hierarchy), re-placed on her: body joints measured by a Meshy
  auto-rig of the same mesh (5 credits, 961 left; its bones used only as points), hand joints read from exact cross
  sections of her hands (`scripts/rig_slices.py`), the right hand mirrored from the left. `scripts/rig_fit.py` turns
  each reference bone onto the new body so its own axes mean the same: the hand and fingers by the whole hand frame
  (direction and the line across the knuckles; by direction alone the fingers' curl axis sat 45 degrees off), the arms
  by direction only (the elbow's sideways hinge; a palm-led twist put the upper arm 68 degrees off), the foot by up.
  Measured against the old wife's joints (`scripts/glb_joint_compare.py`): spine 2-4 deg, lowerarm 5, hand 56 (her
  palms face her thighs at rest, the old wife's do not), upperarm 43 (her arms hang at 20 deg, not 35).
- **Hair.** 3 chains of 4 bones under `head`: `hair_back_1..4`, `hair_l_1..4`, `hair_r_1..4`, placed along the hair
  itself (her head and hair are one separate mesh part reaching down to 1.04 m). Hair vertices outside the skull go
  to the two nearest chain bones, the share growing over 4 cm from the skull; the face stays on the head; locks more
  than 6-12 cm from every chain fade back to the body's own weights (they ride the chest). 9,332 hair vertices.
- **Weights.** Blender bone heat on every deforming bone, no vertex left empty; at most 4 influences.
- **Proofs** (sheet): both fists closed (every finger joint 75 deg about its own X: X is the curl axis on her as on
  the old wife), the hair chains bent 20 deg back, and in the engine the old wife's `Pistol_R` curl on her with the
  fitted pistol at her own fist (`Handoff/held/scripts/grip_proof.py`): her grip location (-0.46, -4.55, 8.11) cm, the
  r_fist rotation.
- **Two things for the lead.** (1) Our `A_Grip_*` curl clips carry each finger's position too: on her they would give
  her the old wife's finger lengths. For her (and any new body) write them rotation-only (grip_proof.py does: her own
  reference translations) or layer only the rotations. (2) Her arms and wrists rest differently from the old wife's,
  so clips should reach her through the IK retargeter (`scripts/retarget.py`, as every body so far), not by sharing the
  old Skeleton asset.
- She has no clothes yet: the human has asked for clothes made from her own body (fitted shells, then an AI texture);
  that is the next job. Nothing about her ships until she is dressed.

### The protagonist v1: the human's male model rigged on the game skeleton (2026-11-12, 22:40-23:20 local)
Delivered: `bodies/protagonist_v1_ue.glb` (not installed), proof sheet `sheets/protagonist_v1_rig.png`, rig report
and landmarks beside it. Same path as the wife v2: `scripts/body_base.py` (5,497 seam vertices welded, subdivided once:
10,038 -> 60,228 triangles, 1.80 m), body joints from a Meshy auto-rig of the subdivided mesh (task
01a1d169-43c2-74fc-8474-afb1eb1a5806, 5 credits, 956 left), hand joints from cross-sections of his left hand
(`protagonist_v1_landmarks.py`: palms forward, the thumb out to the side), `scripts/rig_fit.py --hair-chains 0` with
the accused's skeleton as the reference (68 bones). Bone heat weighted all but 774 vertices (2 %, the small loose pieces
of the face: eyes, beard bits), which went to their nearest bone.
Proofs: both fists close; in the engine the accused's `Pistol_R` curl, rotation only, closes his hand round the fitted
pistol (his fist centre measured 16.2 cm out from the hand bone: big hands; grip (-0.17, -4.02, 11.11) cm with the
accused's r_fist rotation). Against the accused's joints: spine within 2 deg, lowerarm 18, but the head 128 deg and the
hand 102 deg (the reference head bone points another way, and his palms face forward): play clips on him through the
IK retargeter, not straight off the accused's skeleton. His texture still has painted white outline lines.

### Clyde v2 and Vee v3: the human's dressed Meshy models rigged on the game skeleton (2026-11-13, 00:15-01:10 local)
Why: separate Tripo garments draped onto the Tripo bodies by cloth simulation (`scripts/drape_garments.py`) came out
clean at best but never looked designed ("a curse of colours"); Clyde's shirt and coat tore. The human regenerated both
characters dressed, in Meshy and in Tripo; Meshy's full-detail models were chosen (waistcoat, tie, watch chain,
pinstripes, a face with character; Tripo's was smoother but plainer, Meshy's own 10k remesh faceted the face). From now
on the human makes characters in Meshy only.
Delivered: `bodies/clyde_v2_ue.glb`, `bodies/vee_v3_ue.glb`, their landmarks, sheets `sheets/clyde_v2_rig.png` and
`sheets/vee_v3_rig.png` (`scripts/rig_pose_check.py`: arms down from the T, a stride, fists).
- **Reduced by us**, not by Meshy: `scripts/body_base.py --decimate 60000` (edge collapse keeps UVs and the three
  textures): Clyde 461,080 -> 60,000 triangles at 1.80 m, Vee 645,560 -> 59,998 at 1.70 m.
- **Joints**: a Meshy auto-rig of each reduced mesh (5 credits each; ledger), its bones used as points; Vee's two
  elbows disagreed by 4 cm, so her arm joints are the mean of left and right. Hands from exact cross-sections across x
  (`rig_slices.py --axis-x`, new: the hands lie in a T): `clyde_v2_landmarks.py`, `vee_v3_landmarks.py`.
- **Fit and weights**: `rig_fit.py --hair-chains 0` (references: the accused for him, the wife for her). Bone heat
  reached every vertex. Meshy fuses everything into one closed mesh, so Vee's hair is not a separate part and has no
  chains yet; it rides head, neck and back and held when the arms came down.
- **Known**: Clyde's coat skirt is weighted to the thighs, so a stride pulls a panel forward and creases the back;
  that is for real-time cloth on the coat. The test fist leaves the thumb straight (the game's grip clips set it).
- **In the probe**: `/Game/Characters/ClydeV2`, `/Game/Characters/VeeV3`, idle, walk and three pistol clips each
  retargeted from the mannequin and composed with the pistol curl (`art/scripts/prep_bodies.py`); rim 0.8, power 5.
  Clyde's new pistol (the human's Tripo model) turned and sized into the held pistol's frame (`held/scripts/match_held.py`,
  0.24 m) so the existing grip fits: `held/meshes/PistolClyde.glb`. Grips from the measured fists (`ue_fist_centre.py`)
  by the rule used for the other bodies: Clyde (-0.27, -3.32, 7.84) cm, Vee (-0.42, -3.87, 7.92), r_fist rotation of
  the accused and the wife.

### Clyde v2's coat skirt as real-time cloth (2026-11-13, 01:15-02:00 local)
Unreal's own cloth (Chaos Cloth, a Dataflow-built cloth asset), all by script through the editor's tools:
- **The skirt as a section.** `scripts/split_skirt.py --cut 0.95`: below 0.95 m his fused mesh falls into exactly two
  pieces by position (glTF seam copies joined): the legs (12,679 faces) and the coat skirt (4,190 faces, 0.44-0.95 m),
  which gets its own material slot (a copy named CoatSkirt; with the same material the importer merged the slots).
  It also writes the skirt's top 6 cm (the band, pinned) and the rest of the skirt as two plain meshes.
- **The cloth graph** (`art/scripts/ue_cloth_setup.py`, `ue_cloth_graph.py`): the engine's "Skeletal Mesh Cloth"
  template, both imports reading section 1. The pinned band is not painted by hand: band and lower skirt are imported
  as static meshes, the band selected whole ("Pin"), the two merged, and that selection transferred by position onto
  the skirt (349 of 2,174 points; a band alone transferred onto every point). A weight map from it (0 pinned, 1 free)
  drives max distance 0-40 cm; the long-range tethers hang from the pinned points; the body's physics asset (made for
  it) is what the cloth collides with. Built with the terminal's Refresh, bound to LOD 0 section 1.
- **Seen in motion** (`art/scripts/film_cloth.py`: play-in-editor, time slowed to 0.1, frames read with their game time,
  the video at real speed): `art/clyde_coat_cloth.mp4`. The panels hang and swing while the legs stride behind them.
- Not yet: the stiffness, damping and collision values are the template's; tune after a person has seen it. Vee's
  trousers and hair could take the same path (her hair is fused to her head, so it needs its own split first).

### The brother v2 and two elders: Meshy models rigged with automatic hands (2026-11-13, 00:55-01:30 local)
Delivered: `bodies/brother_v2_ue.glb`, `bodies/elder_man_ue.glb`, `bodies/elder_woman_ue.glb`, landmarks and sheets;
in the probe as BrotherV2, ElderMan, ElderWoman with idle, walk and pistol clips; film `art/brother_and_elders.mp4`.
- Same path as Clyde v2 (reduced to 60,000 triangles, a Meshy auto-rig each for the body joints, 5 credits each), but
  the hands were not read by eye: `scripts/auto_landmarks.py` turns each hand to point down along its own direction
  (wrist to its farthest points: a bent wrist put the old man's fingers side-on to a forearm cut), cuts it every 3 mm and
  follows each loop up from the tips; the thumb is the digit that parts nearest the wrist, the fingers are ordered from
  it. Fingers lying together part late; a knuckle is then placed at about half the hand's length. Checked against the
  joints read by eye on Vee v3: tips within 0.6 cm, knuckles within 1.2, the thumb's middle joint 2.2.
- The overcoat man (the judge) had both hands in his coat pockets, fused there: the human is regenerating him.
- To watch: the elder woman's pleated skirt splits between her legs in a stride (a second cloth job, like Clyde's coat);
  the elder man's trousers have olive blotches in the generated texture itself.
