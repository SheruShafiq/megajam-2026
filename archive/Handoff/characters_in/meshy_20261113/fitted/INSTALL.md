# The human's second cast, fitted (claude-cast, Nov 13, 19:29-19:55 by the PC clock)

**Status: approved by the human (20:12 by the PC clock, on the proof sheets: "Yes, all three").** Built, not in the
engine, not played. Ready for the driver to install.

## The bodies
| File | Who (his Meshy model) | Replaces | Skeleton to import onto | Fitted against (frames copied from) |
|---|---|---|---|---|
| `clydev3_ue.glb` | Clyde, model 10 Male Trench Coat | `SK_ClydeV2` | `SK_Accused_Skeleton` | `Handoff/anim/bodies/game/clydev2_ue.glb` (the head-fixed 01:42 fit) |
| `judgev3_ue.glb` | the judge, model 4 Male Long Trench Coat | `SK_JudgeV2` | `SK_Faceless_Skeleton` (as the v2) | `D:/t/gen/judge/judgev2_ue.glb`, the file the game's JudgeV2 matches bone for bone (`AsCharged/Poses/judgev2_skeleton.json`); **not** `bodies/game/judgev2_ue.glb`, which differs from the game's judge by 96 deg at the head and 80-90 deg in two fingers per hand |
| `axonv3_ue.glb` | Axon, model 3 Male Cardigan | `SK_BrotherV2` | `SK_Brother_Skeleton` | `Handoff/anim/bodies/game/brotherv2_ue.glb` (matches the game's exactly) |

Each: 60,000 triangles (reduced by `body_base.py` from 330k to 495k), the game's 68 bones with human_UE names and
hierarchy, bone-heat weights on every vertex, at most 4 influences, three maps at 2048 or less (4 to 5 MB per GLB),
heights 1.80 / 1.80 / 1.78 m, standing in a T, palms down. Imports the same way as the v2 bodies
(`AsCharged/Scripts/install_bodies.py`: point `NEW` at these files; new asset names `SK_ClydeV3`, `SK_JudgeV3`,
`SK_AxonV3` beside the old ones, so `ac.OldBodies` style fallbacks keep working).

**Why the frames were copied from the v2 bodies:** a body that shares a skeleton plays every clip's local rotations
as they are. Copying the v2 bodies' bone-to-anatomy relation (rig_fit.py: each bone keeps the reference's axes, turned
by the smallest rotation; hands matched by the knuckle line) means every clip and per-body grip the v2 bodies use puts
the v3 bones where they put the v2 ones. Measured against the game's own skeleton dumps: every body bone within 22 deg
(Clyde, the judge; feet up to 42 deg, as with Clyde v2), the head 0 deg. Axon's hands differ from Brother v2's rest
values by about 154 deg only because Brother v2 stands in an A with palms back and Axon in a T with palms down; the
anatomy relation is the same.

## Axon refitted, Nov 13 night (his play: "a strange square belly", "shoes twisted in bizarre ways")
**Reimport `axonv3_ue.glb` over `SK_AxonV3`** (same name, same Brother skeleton) **and rewrite his grip clips**
(`/Game/Anim/AxonV3/A_Grip_*` from `grip_curls_cast.json`, body `axonv3`: their rotations moved by up to 16 deg).
His grip points are unchanged (section 4).
- **Cause:** the game plays the old brother's clips on him as they are. He had been fitted against Brother v2,
  whose bones sit differently in the flesh from the old brother's (they were themselves copied from the accused),
  and his knee and ankle joints were placed where Meshy put them, not where the old brother's sit. At the brother's
  rest pose his thighs swung back, his head bowed about 10 deg and his shoes pitched up and turned (pictures:
  `sheets/axonv3_before_after.jpg`).
- **Fix:** fitted against the old brother himself (`Handoff/anim/bodies/brother_ue.glb`, which matches the game's
  brother skeleton exactly), then `scripts/cast_match_rest.py`: the pelvis, spine, neck, head, legs and feet take the
  old brother's rest orientation in the world, so his clips leave those parts standing as Axon stands (checked: 0.02
  deg). Arms and hands keep the fit along the limb (he stands in a T, the brother in an A). Weights as before.
- **Proof:** a turntable in the brother's rest pose (`sheets/axonv3_turnaround.mp4`), belly, feet and hands close
  (`sheets/axonv3_closeups.jpg`), every grip measured in range, the stress poses held. Not in the engine.
- **The same cause is likely behind "the judge's face and body bent all over"** (he wears the faceless skeleton but
  was fitted against Judge v2) **and may touch Clyde** (fitted against Clyde v2, feet 35 deg from the accused's).
  The same two steps (fit against the clip donor, then cast_match_rest.py) apply if either is wanted.

## The hands: read this before the grips go in
1. **His own grips: `grip_curls_cast.json`** (same format as `Handoff/held/grip_curls.json`: engine local rotations,
   cm), bodies `clydev3`, `judgev3`, `axonv3`, every object the v2 bodies have plus `Rest_L/R`. Write them as the
   one-frame `A_Grip_*` clips for each new body with the existing `ue_write_grips.py` route
   (`install_judge_hands.py` shows the call). They were rebuilt per body by anatomy
   (`scripts/cast_hand_check.py --emit`): each finger joint folds toward the palm by the donor's measured amount,
   sideways spread capped (15 deg at the knuckle, 6 at the inner joints), no twist; the thumb's base swings across the
   palm and its two joints fold toward the fingers. Donors: the accused's grips for objects, Brother v2's for
   Pistol (Axon) and Rest, Judge v2's paper pinch folded the right way.
2. **Measured, not eyeballed** (`*v3_hand_angles.json`): open, rest, fist, pistol (and paper on the judge), both
   hands, every finger, thumb and wrist joint as flexion / sideways / twist against limits of a living hand (knuckle
   -25..95, middle -5..115, end -10..90, sideways 25/12/12, twist 15/12/12). **All in range on all three.** Only
   Clyde's "open" hand (the accused's own rest finger keys, as walk clips carry them) splays the little finger 14-17
   deg sideways at its tip: a clip value, not the body; his `Rest` grip covers it.
3. **The grips in the game today bend fingers backwards: fixed grips for the current bodies are here too.**
   Every curl in `Handoff/held/grip_curls.json` folds toward hand-space -Y. On Clyde v2, Vee v3 and Judge v2 (and the
   old accused) -Y is the back of the hand (checked by picture: their palms face down at rest, -Y points up), so their
   fist, pistol, sword, knife, gavel, paper and rest grips all curl the fingers over the back of the hand, 17 to 90
   degrees per joint. Only `brotherv2`'s (palm at -Y) are the right way round. Likely behind "sword grip", "the
   judge's paper hand bends wrongly" and part of "most attacks look poor".
   **`grip_curls_v2_fixed.json`**: bodies `clydev2`, `veev3`, `judgev2` (the game's judge, `D:/t/gen/judge/judgev2_ue.glb`),
   every object plus `Rest_L/R`, rebuilt by the same anatomy and measured in range; pictures:
   `sheets/v2_grips_fixed.png` (Clyde's pistol, Vee's sword, the judge's gavel and paper). Write them over the
   current clips with `ue_write_grips.py` and they help the build tonight, before the v3 bodies go in. Do not give the
   v3 bodies any curl from `grip_curls.json`.
4. **Grip points: measured here, the rule's sign flipped for these hands.** The rule for every body so far (fist
   centre in `hand_r` space, then x+0.2, y-1.9, z*0.685) pushes the handle toward -Y, the palm on the bodies it was
   made for. On the v3 bodies (and Clyde v2, Vee v3, Judge v2) the palm is +Y, so it becomes **x-0.2, y+1.9,
   z*0.685** (right hand; the left as the code mirrors it). Fist centres from the posed skeletons
   (`*v3_grip_points.json`, `r_fist_centre_cm` and `l_fist_centre_cm`; engine cm, hand space), right hand:

   | Body | Gavel fist centre | grip location | Pistol fist centre | grip location |
   |---|---|---|---|---|
   | clydev3 | (-0.67, 1.94, 10.41) | (-0.87, 3.84, 7.13) | (-0.73, 1.47, 11.10) | (-0.93, 3.37, 7.60) |
   | judgev3 | (-0.75, 1.89, 9.96) | (-0.95, 3.79, 6.82) | (-0.80, 1.41, 10.65) | (-1.00, 3.31, 7.29) |
   | axonv3 | (-0.78, 1.89, 10.13) | (-0.98, 3.79, 6.94) | (-1.33, 1.93, 9.90) | (-1.53, 3.83, 6.78) |

   The rotation of a held thing cannot be checked outside the editor (it depends on the held meshes' own axes): the
   hand frames are the accused's turned 180 degrees about the fingers' axis in anatomy, so start from the donor's
   `r_fist` rotation turned 180 about hand Z and look at it in a close-up.

## Weights for layered clothes (done before hand-over)
`scripts/cast_weights.py`: stacked layers (coat over waistcoat over shirt, a lining inside the coat) were weighted
each on its own by bone heat, so at a bent knee or a raised arm the lining poked through the coat in jagged slivers.
Weights are now averaged over 2.5 cm in space (hands left alone), and the coat skirt (its own material slot
`CoatSkirt`, from `split_skirt.py`, ready for cloth) follows the legs half way, the rest on the pelvis. Stress-tested
in Blender (kneel, crouch, gavel overhead, aim, elbows fully bent, trunk and head turned): `sheets/cast_v3_stress.jpg`.
The cloth's pinned band and lower skirt as plain meshes: `cloth/<body>_band.glb`, `cloth/<body>_band_lower.glb`.

## Known, not fixed
- Under extreme bends (an arm straight overhead, a deep knee) the 60,000-triangle surface folds in visible facets,
  exactly as Clyde v2 does today (same picture, same poses): long triangles from the reduction across the joint.
  Not chased: it shows only at the far ends and in close-up.
- In a stride the coat's back vent opens and shows the trouser leg: that is the coat, not a fault.
- Axon rests with his fingers curled (that is how the human's model came); the grips set the fingers absolutely, so
  it shows only where no grip clip plays.
- `AsCharged/Scripts/install_bodies.py` points the judge at `Handoff/anim/bodies/game/judgev2_ue.glb`, which is not
  the judge in the game (head 96 deg, two fingers 80-90 deg off). If anyone reinstalls Judge v2 from it, his clips
  will turn his head wrongly.

## How it was made (so it can be redone)
```
blender -b -P Handoff/anim/scripts/body_base.py -- <Meshy textured GLB> <base.glb> --height 1.80 --decimate 60000
meshy rigging create --model-url <base.glb> --height-meters 1.80 -o <dir>        (5 credits; joints used as points)
blender -b -P Handoff/anim/scripts/rig_joints_dump.py -- <dir>/rigged_character.glb <meshy_joints.json>
python  Handoff/characters_in/meshy_20261113/scripts/cast_landmarks.py <clyde|judge|axon> <meshy_joints.json> <landmarks.json>
blender -b -P Handoff/anim/scripts/rig_fit.py -- <base.glb> <v2 reference GLB> <landmarks.json> <out.glb> --hair-chains 0
blender -b -P Handoff/anim/scripts/split_skirt.py -- <out.glb> <skirt.glb> <band.glb> --cut 0.95        (the coats)
blender -b -P Handoff/characters_in/meshy_20261113/scripts/cast_weights.py -- <skirt.glb or out.glb> <final.glb>
blender -b -P Handoff/characters_in/meshy_20261113/scripts/cast_hand_check.py -- <out.glb> <landmarks.json> <dir> --emit <curls.json> <name> <donor hand_angles.json> bind=none
blender -b -P Handoff/characters_in/meshy_20261113/scripts/cast_hand_check.py -- <out.glb> <landmarks.json> <dir> fist=file:<curls.json>:<name>:Gavel_R ...
```
Hand joints were read from exact cross-sections of each left hand (`rig_slices.py`, 4 mm), the right mirrored (the
sections agree to the millimetre). Working files: `D:/t/gen/cast1113/`.

## Axon's upper chest evened, Nov 14 night (claude-side): `axonv3c_ue.glb`
`axonv3b_ue.glb` (cast_slim_torso, 2d098ab) eases out over the top fifth of the torso, so the band under the collar
(1.33-1.47 m) stayed 1.5-2 cm ahead of the slimmed chest below it: a shelf that reads as a puffed upper chest
side-on. `scripts/cast_chest_profile.py` brings that band back to the chest's line, front half only (3,398 vertices;
positions only, the same skeleton, weights and materials). Side-on, chest to collar is now one smooth line:
-7.0 cm at 1.20 m, -7.4 at 1.35, -7.6 at 1.40, -8.0 at the collar (was -8.1/-8.5). Aim pose checked in Blender (the
arms do not drag the chest forward). Proof: `devlog/look/review_nov14/axon_chest_profile.png`.
**Install:** import as `SK_AxonV3c` on `SK_Brother_Skeleton` (the same way as V3b), point Axon at it. Not in the
engine, not played.
