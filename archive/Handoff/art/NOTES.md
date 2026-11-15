# Art test: the accused through a better pipeline (for the dev log)

Work by the second Claude session (Claude Opus 5.5), 2026-11-12 from about 17:05 local, at the lead's request
after the human's review ("THe model quality is abysmal", "We don't have an artstyle").

## The pipeline
1. A concept image first: fal `fal-ai/nano-banana-pro`, 2K, 2:3, one image. The prompt is the lead's written
   art direction ("painted figurines at night"), with the accused's description and a strict A-pose, plain grey
   background and flat light (prompts in `prompts/`). No game, film, studio or artist is named anywhere.
2. Hyper3D Rodin `generate --image <concept>` with a short text prompt, tier `Gen-2.5-High`, mesh mode `Quad`.
   Why Quad: an even, quad-dominant layout bends cleanly at shoulders, elbows and knees; the first day's bodies
   were `Raw` (dense triangles, about 34k) and creased at the joints.
3. Rodin `rigging --bone-template human_UE --format fbx` (the same skeleton family as the game's bodies).
4. `Handoff/anim/scripts/prep_body_v2.py` at 1.80 m (feet on the floor, no weight on helper bones, legs split).
5. Into the probe project, retarget idle and walk (engine template) and the cut (Meshy library, the accused's
   own rig) onto it, and photograph it beside the current accused: `scripts/art_sheet.py`.

## Attempts
| # | Concept | Rodin | Result |
|---|---|---|---|
| 1 | `prompts/accused_concept_v1.json`: painted figurine, simplified planes, calm face | generate `1c89cc9e-3386-4d3b-b2f1-498a9ab973e8`, rig `2b82467a-ea3b-4bdb-91f4-1fe22706253b` | Sheet `accused_art_test_v1.png`. Better than the current accused in every frame (proportions, suit, hands, a face that holds in the dark; walk and cut deform cleanly). Misses the direction: the face is photographic, with fine wrinkles, and the texture speckles at the shadow edge under the lamp. The concept image was already that way. |
| 2 | `prompts/accused_concept_v2.json`: the same, pushed to "a carved and hand-painted wooden statuette", large planes, a smooth mask-like face, no wrinkles or pores | generate `9f82d94c-0d9d-4b81-91ec-7239c7f771ff`, rig in `D:\t\gen\art_accused_v2\ids.txt` | Sheet `accused_art_test_v2.png` (current, attempt 1, attempt 2, attempt 2 with weak normals; each body lit by the same lamp at the same offset). On the direction: carved and painted, the face in clean planes, calm and mask-like; the suit in large planes with brushed paint. Under the lamp the face holds with no speckle at the shadow edge, so attempt 1's speckle came from its photographic concept, not only the normal map. Fingers more joined than attempt 1. Walk and cut deform cleanly. Recommended. |

The normal-map question (the lead's): the same body was also built with its normal map faded 70 % toward flat
(`rig_n30`). In Blender it is attempt 2 slightly flatter. In the engine its face came out pale and featureless,
although its material uses the right three textures; not explained, so no conclusion is drawn from it. Attempt 2
as generated needs no change.

## Paid calls
| Time (local) | Tool | What for | Input | Cost | Balance after |
|---|---|---|---|---|---|
| 17:13 | fal nano-banana-pro | concept v1 of the accused | `prompts/accused_concept_v1.json` (request `01a1d08c-7f0c-7e50-9fbd-b1fd18f4a854`) | $0.15 | fal log |
| 17:18 | Rodin generate, Gen-2.5-High, Quad | the accused, attempt 1 | concept v1 image + short prompt | 0.5 credit | 423.5 total |
| 17:24 | Rodin rigging, human_UE | the accused, attempt 1 | generation above | 0.5 credit | 423.0 total |
| ~17:27 | fal nano-banana-pro | concept v2 of the accused | `prompts/accused_concept_v2.json` | $0.15 | fal log |
| ~17:28 | Rodin generate, Gen-2.5-High, Quad | the accused, attempt 2 | concept v2 image + short prompt | 0.5 credit | |
| ~17:31 | Rodin rigging, human_UE | the accused, attempt 2 | generation above | 0.5 credit | 422.0 total (15 regular + 407 subscription) |
Test total so far: 2.0 Rodin credits of the 25 allowed, $0.30 of fal's $3.
(The bedroom furniture, a separate job, took 3.0 Rodin credits: see `Handoff/props`.)

## Attempt 3: the accused without a face (2026-11-12, 19:05-19:15 local)
The human wants figures with no mouths; ours is the judge's language, a smooth blank head (no franchise named in any
prompt). `prompts/accused_concept_v3_faceless.json`: attempt 2's prompt with the face replaced by "a smooth,
featureless oval with no face at all ... like a carved and painted wooden egg", the hair kept as a carved cap (so he
reads as the same man), and the hands asked for "all five fingers clearly separated".
| Time (local) | Tool | What | Ids | Cost | Balance |
|---|---|---|---|---|---|
| 19:06 | fal nano-banana-pro | concept v3 | `generated/fal/accused_concept_v3_faceless/` | $0.15 | fal log |
| 19:07 | Rodin generate, Gen-2.5-High, Quad | the faceless accused | `83261fe7-fde6-401f-8dec-276beeecad63` | 0.5 | |
| 19:09 | Rodin rigging, human_UE | the same | `97c16355-fca3-4566-b5f1-f843c6fa8f43` | 0.5 | 418.5 (15 + 403.5) |
Prepped at 1.80 m (`Handoff/anim/bodies/accused_faceless_ue.glb`), in the probe as `AccusedV4` with Idle, Walk_F,
Atk_Cut and Pistol_Aim retargeted. Sheet: `accused_art_test_v3_faceless.png` (current, attempt 2, attempt 3).
What it shows:
- The head reads: a smooth carved oval, the hair a carved cap; in the dark under the lamp it is a clean warm shape
  with nothing to go wrong. Under the lamp a faint wood-grain ring shows on the face (painted into the texture).
- The suit came out mid-grey, lighter than attempt 2's charcoal (the concept image is that grey).
- The hands are still close to mittens: in the close-up the fingers part only near the tips, although every finger
  joint drives its own vertices (the right hand's index base is the main bone of 139 vertices). The concept's
  separated fingers did not survive the 3D generation.
- Walk and the cut deform cleanly; the concept's arms hung closer than an A-pose (63 cm wide), the rig coped.
Test total: 3.0 Rodin credits, $0.45 fal.
